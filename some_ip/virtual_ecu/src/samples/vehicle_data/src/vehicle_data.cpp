// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "vehicle_data.h"

#include <arpa/inet.h>
#include <netinet/in.h>

#include <inttypes.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vsomeip_ids.h>
#include <vsomeip_log.h>
#include <vsomeip_virtual_ecu.h>

#include <cstdint>
#include <cstdlib>
#include <memory>

constexpr vsomeip::service_t VEHICLE_DATA_SERVICE_ID = 0x2100;
constexpr vsomeip::instance_t VEHICLE_DATA_INSTANCE_ID = 0x1000;

constexpr vsomeip::event_t CURRENT_GEAR_EVENT = 0x8210;
constexpr vsomeip::event_t VEHICLE_SPEED_VSE_EVENT = 0x8211;

namespace virtual_ecu {

VehicleDataService::VehicleDataService()
    : AbstractService(SomeIpIdentifier{.serviceId = VEHICLE_DATA_SERVICE_ID,
                                       .instanceId = VEHICLE_DATA_INSTANCE_ID,
                                       .major = 1,
                                       .minor = 0}),
      stopOffer(false) {}

VehicleDataService::~VehicleDataService() {}

EventMap VehicleDataService::getEvents() const {
  EventMap events = EventMap();
  const std::set<vsomeip::eventgroup_t> cg = {0x9210};

  const std::set<vsomeip::eventgroup_t> vs_vse = {0x9211};

  events[CURRENT_GEAR_EVENT] = cg;

  events[VEHICLE_SPEED_VSE_EVENT] = vs_vse;

  return events;
}

void VehicleDataService::onStop(std::shared_ptr<vsomeip::application> app) {
  AbstractService::onStop(app);
  stopOffer = true;
  offer_thread.join();
}

void VehicleDataService::sendVehicleData(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app, VehicleData &vehicle_data) {
  std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
  uint8_t serialized_data[8];

  // Set "speed" field
  uint32_t serialized_speed = htonl(vehicle_data.speed);
  memcpy(serialized_data, &serialized_speed, sizeof(serialized_speed));

  // Set "precise_speed" field
  serialized_speed =
      htonl(*reinterpret_cast<uint32_t const *>(&vehicle_data.speed));
  memcpy(serialized_data + 4, &serialized_speed, sizeof(serialized_speed));

  // publish speed
  std::vector<vsomeip::byte_t> speed_payload(serialized_data,
                                             serialized_data + 8);
  payload->set_data(speed_payload);
  app->notify(VEHICLE_DATA_SERVICE_ID, VEHICLE_DATA_INSTANCE_ID,
              VEHICLE_SPEED_VSE_EVENT, payload);

  // publish current gear
  std::vector<vsomeip::byte_t> gear_payload;
  gear_payload.push_back(vehicle_data.gear);
  payload->set_data(gear_payload);
  app->notify(VEHICLE_DATA_SERVICE_ID, VEHICLE_DATA_INSTANCE_ID,
              CURRENT_GEAR_EVENT, payload);
}

void VehicleDataService::onInit(std::shared_ptr<vsomeip::runtime> runtime,
                                std::shared_ptr<vsomeip::application> app) {
  offer_thread =
      std::thread(&VehicleDataService::offer_events, this, runtime, app);
}

void SimulatedVehicleDataService::offer_events(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  uint32_t max_speed = 60;
  uint32_t current_speed = 0;
  // Current gear is always D since we are driving. Consider changing to 0 (P)
  // when speed is 0
  uint8_t current_gear = 0;
  uint8_t max_gear = 3;
  VehicleDataService::VehicleData vehicle_data;
  while (!stopOffer) {
    vehicle_data.speed = current_speed;
    vehicle_data.gear = current_gear;

    sendVehicleData(runtime, app, vehicle_data);

    current_speed += 1;
    if (current_speed > max_speed) {
      current_speed = 0;
    }

    // Change the gear every 5 mph
    if (current_speed % 5 == 0) {
      current_gear += 1;
      if (current_gear > max_gear) {
        current_gear = 0;
      }
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}

ExternalVehicleDataService::ExternalVehicleDataService(int port)
    : VehicleDataService(), port(port) {}

// Function to handle communication with a connected client
void ExternalVehicleDataService::handleClient(
    int client_socket, std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  LOG_I("Handling client on socket: %d", client_socket);

  char buffer[1024];            // Buffer to read data into
  std::string line_buffer = ""; // Buffer to accumulate line data
  VehicleDataService::VehicleData vehicle_data;

  // Loop forever to read data from this client
  while (!stopOffer) {
    memset(buffer, 0, sizeof(buffer)); // Clear the buffer

    // Receive data from the client
    ssize_t bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);

    if (bytes_received > 0) {
      line_buffer.append(
          buffer, bytes_received); // Append received data to the line buffer

      size_t newline_pos;
      while ((newline_pos = line_buffer.find('\n')) != std::string::npos) {
        std::string complete_line = line_buffer.substr(0, newline_pos);

        // Process the complete_line here
        LOG_I("Received from client %d: %s", client_socket,
              complete_line.c_str());

        line_buffer.erase(
            0, newline_pos + 1); // Remove the processed line from the buffer

        int items_scanned = sscanf(complete_line.c_str(), "%f|%" SCNu8,
                                   &(vehicle_data.speed), &(vehicle_data.gear));

        if (items_scanned != 2) {
          LOG_E("Invalid line, ignoring: %s", complete_line.c_str());
        } else {
          LOG_I("Speed: %f, gear: %u", vehicle_data.speed, vehicle_data.gear);
        }

        sendVehicleData(runtime, app, vehicle_data);
      }
    } else if (bytes_received == 0) {
      // Connection closed by client
      LOG_I("Client on socket %d disconnected.", client_socket);
      break; // Exit the reading loop for this client
    } else {
      // Handle error during recv()
      LOG_E("recv error");
      break; // Exit the reading loop for this client
    }
  }

  close(client_socket); // Close the client socket when the handling is done
};
int ExternalVehicleDataService::createServer(int *result_server_socket) {
  // Create a socket
  int server_socket = socket(AF_INET, SOCK_STREAM, 0);
  if (server_socket == -1) {
    LOG_E("Error creating socket");
    return 1;
  }

  // Bind the socket to an address and port
  sockaddr_in server_address;
  server_address.sin_family = AF_INET;
  server_address.sin_port = htons(port);       // Choose a port number
  server_address.sin_addr.s_addr = INADDR_ANY; // Listen on all interfaces

  if (bind(server_socket, (struct sockaddr *)&server_address,
           sizeof(server_address)) == -1) {
    LOG_E("Error binding socket");
    close(server_socket);
    return 1;
  }

  // Listen for incoming connections
  int backlog = 1; // Maximum number of pending connections
  if (listen(server_socket, backlog) == -1) {
    LOG_E("Error listening on socket");
    close(server_socket);
    return 1;
  }

  *result_server_socket = server_socket;
  return 0;
}

void ExternalVehicleDataService::offer_events(
    std::shared_ptr<vsomeip::runtime> runtime,
    std::shared_ptr<vsomeip::application> app) {
  std::shared_ptr<vsomeip::payload> payload = runtime->create_payload();
  int server_socket = 0;
  if (createServer(&server_socket)) {
    LOG_E("Failed to create server");
    return;
  }

  // Accept incoming connections and handle them
  while (!stopOffer) {
    sockaddr_in client_address;
    socklen_t client_address_len = sizeof(client_address);

    LOG_I("Waiting for incoming connections...");

    int client_socket = accept(
        server_socket, (struct sockaddr *)&client_address, &client_address_len);
    if (client_socket == -1) {
      LOG_E("Error accepting connection");
      continue; // Continue waiting for other connections
    }

    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(client_address.sin_addr), client_ip, INET_ADDRSTRLEN);
    int client_port = ntohs(client_address.sin_port);
    LOG_I("Accepted connection from %s: %d", client_ip, client_port);

    // Handle the client communication
    handleClient(client_socket, runtime, app);
  }

  close(server_socket);
}

} // namespace virtual_ecu

using namespace virtual_ecu;

int main(int argc, char *argv[]) {
  int port = -1;

  if (argc > 2) {
    LOG_E("Invalid arguments.");
    LOG_E("Usage: vehicle_data_sample [host port]");
    return 1;
  }

  if (argc > 1) {
    int items_scanned = sscanf(argv[1], "%u", &port);
    if (items_scanned != 1) {
      LOG_E("Host port argument not valid unsigned int: %s", argv[1]);
      return 1;
    }
  }

  std::shared_ptr<VehicleDataService> vehicle_data_service;

  if (port == -1) {
    vehicle_data_service = std::make_shared<SimulatedVehicleDataService>();
  } else {
    vehicle_data_service = std::make_shared<ExternalVehicleDataService>(port);
  }

  VirtualEcuBase ecu =
      VirtualEcuBase({vehicle_data_service}, "vehicle_data_sample");
  ecu.start();
  return 0;
}

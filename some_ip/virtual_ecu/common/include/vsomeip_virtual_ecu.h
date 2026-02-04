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

#ifndef VIRTUAL_ECU_BASE_H
#define VIRTUAL_ECU_BASE_H

#include <vsomeip_abstract_service.h>

#include <memory>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {

class VirtualEcuBase {
public:
  VirtualEcuBase(std::vector<std::shared_ptr<AbstractService>> services,
                 const std::string &name);
  ~VirtualEcuBase();
  void start();
  void stop();

private:
  std::shared_ptr<vsomeip::runtime> mRuntime;
  std::shared_ptr<vsomeip::application> mApp;

  std::vector<std::shared_ptr<AbstractService>> mOfferedServices;
  std::unordered_map<SomeIpIdentifier,
                     std::vector<std::shared_ptr<AbstractService>>,
                     SomeIpIdentifierHash>
      mRequestedServices;

  void onVsomeipStateChange(vsomeip::state_type_e state);

  void registerServices();
};
} // namespace virtual_ecu

#endif

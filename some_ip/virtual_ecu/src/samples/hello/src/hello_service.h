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
#ifndef HELLO_SAMPLE_H
#define HELLO_SAMPLE_H

#include <vsomeip_abstract_service.h>

#include <vsomeip/vsomeip.hpp>

namespace virtual_ecu {
class HelloService : public AbstractService {
public:
  HelloService();

  void
  onVsomeipRequest(std::shared_ptr<vsomeip::runtime> runtime,
                   std::shared_ptr<vsomeip::application> app,
                   const std::shared_ptr<vsomeip::message> &request) override;

  std::vector<vsomeip::method_t> getMethods() const override;

private:
  std::string read_utf_string_with_bom(vsomeip::byte_t *data,
                                       vsomeip::length_t len);
  std::vector<vsomeip::byte_t>
  create_say_hello_payload(const std::string &name);
};
} // namespace virtual_ecu

#endif

// Copyright 2016 The Android Open Source Project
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

#include "webservd/binder_server.h"

using android::sp;

using android::binder::Status;

using android::webservd::IProtocolHandler;

using std::string;
using std::unique_ptr;
using std::vector;

namespace webservd {

Status BinderServer::Ping(string* result) {
  *result = "Web Server is running.";
  return Status::ok();
}

Status BinderServer::GetDefaultRequestTimeout(int32_t* timeout_seconds) {
  *timeout_seconds = 0;
  return Status::ok();
}

Status BinderServer::GetProtocolHandlers(
    const string& /*name*/,
    vector<sp<IBinder>>* result) {
  *result = vector<sp<IBinder>>();
  return Status::ok();
}

}  // namespace webservd

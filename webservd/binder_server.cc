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

#include <set>

#include "webservd/binder_server.h"
#include "webservd/protocol_handler.h"
#include "android/webservd/BnProtocolHandler.h"

using android::sp;

using android::binder::Status;

using android::webservd::IProtocolHandler;
using android::webservd::IRequestHandler;

using std::set;
using std::string;
using std::unique_ptr;
using std::vector;

namespace webservd {
namespace {
class BinderProtocolHandler : public android::webservd::BnProtocolHandler {
 public:
  BinderProtocolHandler(const Config::ProtocolHandler& config)
      : config_(config) {
  }

  Status AddRequestHandler(const sp<IRequestHandler>& handler) override {
    handlers_.insert(handler);
    return Status::ok();
  }

  Status RemoveRequestHandler(const sp<IRequestHandler>& handler) override {
    handlers_.erase(handler);
    return Status::ok();
  }

  Status GetName(string* name) override {
    *name = config_.name;
    return Status::ok();
  }

  Status GetPort(int32_t* port) override {
    *port = config_.port;
    return Status::ok();
  }

  Status GetProtocol(string* protocol) override {
    *protocol = config_.use_tls ? "https" : "http";
    return Status::ok();
  }

  Status GetCertificateFingerprint(unique_ptr<vector<uint8_t>>* fingerprint)
      override {
    if (!config_.use_tls) {
      *fingerprint = nullptr;
    } else {
      // Note: config_.certificate_fingerprint is listed as a brillo::Blob,
      // which at time of writing is an alias to vector<uint8_t>. This will
      // break if that changes.
      *fingerprint = unique_ptr<vector<uint8_t>>(new vector<uint8_t>(
          config_.certificate_fingerprint));
    }

    return Status::ok();
  }

 private:
  Config::ProtocolHandler config_;
  set<sp<IRequestHandler>> handlers_;

  DISALLOW_COPY_AND_ASSIGN(BinderProtocolHandler);
};

}  // namespace

BinderServer::BinderServer(const Config& config)
    : config_(config) {
  for (const auto& handler_config : config_.protocol_handlers) {
    auto handler = new BinderProtocolHandler(handler_config);
    protocol_handlers_.push_back(sp<IProtocolHandler>(handler));
  }
}

Status BinderServer::Ping(string* result) {
  *result = "Web Server is running.";
  return Status::ok();
}

Status BinderServer::GetDefaultRequestTimeout(int32_t* timeout_seconds) {
  *timeout_seconds = config_.default_request_timeout_seconds;
  return Status::ok();
}

Status BinderServer::GetProtocolHandlers(
    const string& name,
    vector<sp<IBinder>>* result) {
  result->clear();

  for (auto handler : protocol_handlers_) {
    string handler_name;

    if (name.empty()) {
      result->push_back(IProtocolHandler::asBinder(handler));
      continue;
    }

    // No reason for this to fail on the server side
    CHECK(handler->GetName(&handler_name).isOk());

    if (handler_name == name) {
      result->push_back(IProtocolHandler::asBinder(handler));
    }
  }

  return Status::ok();
}

}  // namespace webservd

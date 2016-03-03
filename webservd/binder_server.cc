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

#include <brillo/http/http_request.h>
#include <brillo/mime_utils.h>

#include "webservd/binder_request.h"
#include "webservd/binder_server.h"
#include "webservd/protocol_handler.h"
#include "webservd/request_handler_interface.h"
#include "android/webservd/BnProtocolHandler.h"

using android::sp;
using android::String8;

using android::binder::Status;

using android::webservd::IProtocolHandler;
using android::webservd::IRequestHandler;
using android::webservd::IHttpRequest;
using android::webservd::HttpRequest;

using std::set;
using std::string;
using std::unique_ptr;
using std::vector;

namespace webservd {
namespace {

class BinderRequestHandler : public RequestHandlerInterface {
 public:
  BinderRequestHandler(const sp<IRequestHandler>& handler)
      : handler_(handler) {}

  void HandleRequest(Request* request) override {
    sp<IHttpRequest> binder_request(new HttpRequest(request));
    if (!handler_->ProcessRequest(binder_request).isOk()) {
      request->Complete(brillo::http::status_code::InternalServerError, {},
                        brillo::mime::text::kPlain, "Internal server error");
    }
  }

 private:
  sp<IRequestHandler> handler_;

  DISALLOW_COPY_AND_ASSIGN(BinderRequestHandler);
};

class BinderProtocolHandler : public android::webservd::BnProtocolHandler {
 public:
  BinderProtocolHandler(string name, BinderServer* server)
      : impl_(name, server) {}

  bool Start(const Config::ProtocolHandler& config) {
    return impl_.Start(config);
  }

  Status AddRequestHandler(const string& url, const string& method,
                           const sp<IRequestHandler>& handler, string* ret)
        override {
    *ret = impl_.AddRequestHandler(url, method,
        unique_ptr<RequestHandlerInterface>(new BinderRequestHandler(handler)));
    return Status::ok();
  }

  Status RemoveRequestHandler(const string& guid) override {
    if (impl_.RemoveRequestHandler(guid)) {
      return Status::ok();
    }

    return Status::fromExceptionCode(
        Status::EX_ILLEGAL_ARGUMENT,
        String8{"No such handler registered"});
  }

  Status GetName(string* name) override {
    *name = impl_.GetName();
    return Status::ok();
  }

  Status GetPort(int32_t* port) override {
    *port = impl_.GetPort();
    return Status::ok();
  }

  Status GetProtocol(string* protocol) override {
    *protocol = impl_.GetProtocol();
    return Status::ok();
  }

  Status GetCertificateFingerprint(vector<uint8_t>* fingerprint)
      override {
    // Note: ProtocolHandler::GetCertificateFingerprint returns a brillo::Blob,
    // which at time of writing is an alias to vector<uint8_t>. This will break
    // if that changes.
    *fingerprint = impl_.GetCertificateFingerprint();

    return Status::ok();
  }

 private:
  ProtocolHandler impl_;

  DISALLOW_COPY_AND_ASSIGN(BinderProtocolHandler);
};

}  // namespace

base::FilePath BinderServer::GetUploadDirectory() const {
  base::FilePath upload_dir;
#ifdef __ANDROID__
  upload_dir = base::FilePath{"/data/misc/webservd/uploads"};
#else
  CHECK(base::GetTempDir(&upload_dir));
#endif
  return upload_dir;
}

BinderServer::BinderServer(const Config& config)
    : config_(config) {
  for (const auto& handler_config : config_.protocol_handlers) {
    sp<BinderProtocolHandler> handler_ptr{
        new BinderProtocolHandler(handler_config.name, this)};

    if (handler_ptr->Start(handler_config)) {
      protocol_handlers_.push_back(handler_ptr);
    }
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

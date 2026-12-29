#include "../aws_secret.h"

#include <functional>
#include <iostream>
#include <stdexcept>

#include <aws/core/Aws.h>
#include <aws/core/auth/AWSCredentials.h>
#include <aws/secretsmanager/SecretsManagerClient.h>
#include <aws/secretsmanager/model/GetSecretValueRequest.h>

using Aws::SecretsManager::SecretsManagerClient;
using Aws::SecretsManager::SecretsManagerError;
using Aws::SecretsManager::SecretsManagerErrors;
using Aws::SecretsManager::Model::GetSecretValueOutcome;
using Aws::SecretsManager::Model::GetSecretValueRequest;
using Aws::SecretsManager::Model::GetSecretValueResult;

namespace {

class FakeClient : public SecretsManagerClient {
public:
  explicit FakeClient(GetSecretValueOutcome outcome)
    : SecretsManagerClient(Aws::Auth::AWSCredentials("id", "key")), m_outcome(std::move(outcome)) {}

  GetSecretValueOutcome GetSecretValue(const GetSecretValueRequest& request) const override {
    requestedId = request.GetSecretId();
    return m_outcome;
  }

  mutable std::string requestedId;

private:
  GetSecretValueOutcome m_outcome;
};

void expectEqual(const std::string& actual, const std::string& expected) {
  if (actual != expected) throw std::runtime_error("expected '" + expected + "', got '" + actual + "'");
}

std::string failureOf(const std::function<void()>& call) {
  try {
    call();
  } catch (const std::exception& e) {
    return e.what();
  }
  return "no failure";
}

void returnsTheTextOfTheRequestedSecret() {
  GetSecretValueResult result;
  result.SetSecretString("{\"type\":\"service_account\"}");
  const FakeClient client(result);
  expectEqual(readSecret(client, "some/secret"), "{\"type\":\"service_account\"}");
  expectEqual(client.requestedId, "some/secret");
}

void reportsWhyAwsRefused() {
  const FakeClient client(SecretsManagerError(Aws::Client::AWSError<SecretsManagerErrors>(
    SecretsManagerErrors::ACCESS_DENIED, "AccessDeniedException", "not authorized", false)));
  expectEqual(failureOf([&] { readSecret(client, "some/secret"); }), "AccessDeniedException: not authorized");
}

void refusesASecretWithoutText() {
  const FakeClient client(GetSecretValueResult{});
  expectEqual(failureOf([&] { readSecret(client, "some/secret"); }), "the secret has no text value");
}

}

int main() {
  Aws::SDKOptions options;
  Aws::InitAPI(options);
  int failures = 0;
  const auto run = [&](const char* name, void (*test)()) {
    const std::string failure = failureOf(test);
    const bool passed = failure == "no failure";
    if (!passed) failures++;
    std::cout << (passed ? "ok   " : "FAIL ") << name << (passed ? "" : ": " + failure) << "\n";
  };
  run("returns the text of the requested secret", returnsTheTextOfTheRequestedSecret);
  run("reports why AWS refused", reportsWhyAwsRefused);
  run("refuses a secret without text", refusesASecretWithoutText);
  Aws::ShutdownAPI(options);
  return failures ? 1 : 0;
}

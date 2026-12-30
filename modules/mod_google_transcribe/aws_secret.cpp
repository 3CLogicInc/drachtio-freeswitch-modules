#include "aws_secret.h"

#include <stdexcept>

#include <aws/core/Aws.h>
#include <aws/secretsmanager/SecretsManagerClient.h>
#include <aws/secretsmanager/model/GetSecretValueRequest.h>

namespace {

class AwsApi {
public:
  AwsApi() {
    m_options.httpOptions.initAndCleanupCurl = false;
    m_options.cryptoOptions.initAndCleanupOpenSSL = false;
    Aws::InitAPI(m_options);
  }
  ~AwsApi() { Aws::ShutdownAPI(m_options); }

  AwsApi(const AwsApi&) = delete;
  AwsApi& operator=(const AwsApi&) = delete;

private:
  Aws::SDKOptions m_options;
};

}

std::string readSecret(const Aws::SecretsManager::SecretsManagerClient& client, const std::string& secretId) {
  Aws::SecretsManager::Model::GetSecretValueRequest request;
  request.SetSecretId(secretId);

  const auto outcome = client.GetSecretValue(request);
  if (!outcome.IsSuccess()) {
    const auto& error = outcome.GetError();
    throw std::runtime_error(error.GetExceptionName() + ": " + error.GetMessage());
  }

  std::string value = outcome.GetResult().GetSecretString();
  if (value.empty()) throw std::runtime_error("the secret has no text value");
  return value;
}

std::string readSecret(const std::string& secretId) {
  const AwsApi api;
  const Aws::SecretsManager::SecretsManagerClient client;
  return readSecret(client, secretId);
}

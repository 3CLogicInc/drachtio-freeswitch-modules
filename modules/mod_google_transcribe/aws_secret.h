#ifndef __AWS_SECRET_H__
#define __AWS_SECRET_H__

#include <string>

namespace Aws {
namespace SecretsManager {
class SecretsManagerClient;
}
}

std::string readSecret(const std::string& secretId);
std::string readSecret(const Aws::SecretsManager::SecretsManagerClient& client, const std::string& secretId);

#endif

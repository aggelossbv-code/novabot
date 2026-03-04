// Example C++ client for Discord KeyAuth Bot
// This shows how to integrate the authentication into your Nova application

#include <Windows.h>
#include <winhttp.h>
#include <string>
#include <sstream>
#include <iostream>

#pragma comment(lib, "winhttp.lib")

class KeyAuth {
private:
    std::string api_url;
    std::string api_secret;
    int api_port;

    // Get HWID (Hardware ID)
    std::string GetHWID() {
        std::string hwid;
        
        // Get CPU ID
        int cpuInfo[4] = { 0 };
        __cpuid(cpuInfo, 0);
        char cpu[32];
        sprintf_s(cpu, "%08X%08X%08X", cpuInfo[1], cpuInfo[2], cpuInfo[3]);
        hwid += cpu;
        
        // Get Volume Serial Number
        DWORD volumeSerial;
        if (GetVolumeInformationA("C:\\", NULL, 0, &volumeSerial, NULL, NULL, NULL, 0)) {
            char volume[16];
            sprintf_s(volume, "%08X", volumeSerial);
            hwid += volume;
        }
        
        return hwid;
    }

    // Make HTTP POST request
    std::string HttpPost(const std::string& server, int port, const std::string& path, const std::string& data) {
        std::wstring wserver(server.begin(), server.end());
        std::wstring wpath(path.begin(), path.end());
        
        HINTERNET hSession = WinHttpOpen(L"Nova KeyAuth/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS, 0);
        
        if (!hSession) return "";
        
        HINTERNET hConnect = WinHttpConnect(hSession, wserver.c_str(), port, 0);
        if (!hConnect) {
            WinHttpCloseHandle(hSession);
            return "";
        }
        
        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", wpath.c_str(),
            NULL, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            0);
        
        if (!hRequest) {
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return "";
        }
        
        std::wstring headers = L"Content-Type: application/json\r\n";
        
        BOOL bResults = WinHttpSendRequest(hRequest,
            headers.c_str(), -1,
            (LPVOID)data.c_str(), data.length(),
            data.length(), 0);
        
        if (bResults) {
            bResults = WinHttpReceiveResponse(hRequest, NULL);
        }
        
        std::string response;
        if (bResults) {
            DWORD dwSize = 0;
            DWORD dwDownloaded = 0;
            LPSTR pszOutBuffer;
            
            do {
                dwSize = 0;
                if (!WinHttpQueryDataAvailable(hRequest, &dwSize)) break;
                
                pszOutBuffer = new char[dwSize + 1];
                if (!pszOutBuffer) break;
                
                ZeroMemory(pszOutBuffer, dwSize + 1);
                
                if (!WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded)) {
                    delete[] pszOutBuffer;
                    break;
                }
                
                response += std::string(pszOutBuffer, dwDownloaded);
                delete[] pszOutBuffer;
                
            } while (dwSize > 0);
        }
        
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        
        return response;
    }

public:
    KeyAuth(const std::string& url, const std::string& secret, int port = 8080) 
        : api_url(url), api_secret(secret), api_port(port) {}

    struct AuthResult {
        bool success;
        std::string message;
        std::string expires_at;
    };

    AuthResult Verify(const std::string& username, const std::string& password, const std::string& license) {
        AuthResult result;
        result.success = false;
        
        std::string hwid = GetHWID();
        
        // Build JSON request
        std::stringstream json;
        json << "{"
             << "\"api_secret\":\"" << api_secret << "\","
             << "\"username\":\"" << username << "\","
             << "\"password\":\"" << password << "\","
             << "\"license\":\"" << license << "\","
             << "\"hwid\":\"" << hwid << "\""
             << "}";
        
        std::string response = HttpPost(api_url, api_port, "/verify", json.str());
        
        if (response.empty()) {
            result.message = "Failed to connect to authentication server";
            return result;
        }
        
        // Parse JSON response (simple parsing - you may want to use a JSON library)
        if (response.find("\"success\":true") != std::string::npos) {
            result.success = true;
            
            // Extract message
            size_t msgPos = response.find("\"message\":\"");
            if (msgPos != std::string::npos) {
                msgPos += 11;
                size_t msgEnd = response.find("\"", msgPos);
                result.message = response.substr(msgPos, msgEnd - msgPos);
            }
            
            // Extract expires_at
            size_t expPos = response.find("\"expires_at\":\"");
            if (expPos != std::string::npos) {
                expPos += 14;
                size_t expEnd = response.find("\"", expPos);
                result.expires_at = response.substr(expPos, expEnd - expPos);
            }
        } else {
            // Extract error message
            size_t msgPos = response.find("\"message\":\"");
            if (msgPos != std::string::npos) {
                msgPos += 11;
                size_t msgEnd = response.find("\"", msgPos);
                result.message = response.substr(msgPos, msgEnd - msgPos);
            } else {
                result.message = "Authentication failed";
            }
        }
        
        return result;
    }
};

// Example usage
int main() {
    // Initialize KeyAuth with your server details
    KeyAuth auth("localhost", "your_api_secret_here", 8080);
    
    // Get credentials from user
    std::string username, password, license;
    
    std::cout << "Username: ";
    std::getline(std::cin, username);
    
    std::cout << "Password: ";
    std::getline(std::cin, password);
    
    std::cout << "License Key: ";
    std::getline(std::cin, license);
    
    // Verify license
    std::cout << "\nVerifying license..." << std::endl;
    KeyAuth::AuthResult result = auth.Verify(username, password, license);
    
    if (result.success) {
        std::cout << "✓ " << result.message << std::endl;
        std::cout << "Expires: " << result.expires_at << std::endl;
        std::cout << "\nAccess granted! Starting application..." << std::endl;
        
        // Continue with your application
        // ...
        
    } else {
        std::cout << "✗ " << result.message << std::endl;
        std::cout << "\nAccess denied!" << std::endl;
        return 1;
    }
    
    return 0;
}

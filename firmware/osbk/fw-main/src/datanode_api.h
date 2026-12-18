#ifndef DATANODE_API_H
#define DATANODE_API_H

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

struct HttpResponse {
    int code;
    String payload;
};

class DatanodeApi {
   private:
    static constexpr const char* TAG = "DatanodeApi";
    String url;
    const char* token;
    HTTPClient* http;
    WiFiClientSecure* client;

    // some constants
    struct Paths {
        static constexpr const char* DATA = "/data";
        static constexpr const char* ITEMS = "/items";
        static constexpr const char* VERSION = "/system/version";
        static constexpr const char* NEW_TOKEN = "/token/new";
    };

    struct Params {
        static constexpr const char* NEW_TOKEN = "newToken";
        static constexpr const char* IGNORE_DUPLICATES = "ignoreDuplicates";
        static constexpr const char* PAGE = "page";
        static constexpr const char* SIZE = "size";
        static constexpr const char* WHERE = "where";
        static constexpr const char* INCLUDE_FROZEN = "includeFrozen";
        static constexpr const char* ITEM_UUID = "itemUUID";
    };

    void setHeaders();
    void setRequestUrl(const String& path);
    String trimUrl(const String& url);
    void addRequestParam(String& path, const char* key, const char* val);
    HttpResponse post(const String& path, const char* body);
    HttpResponse get(const String& path);

   public:
    DatanodeApi(const String& url_, const char* token_, HTTPClient* http_,
                WiFiClientSecure* client_)
        : url(trimUrl(url_)), token(token_), http(http_), client(client_) {}

    HttpResponse postData(const char* body, bool newToken = false, bool ignoreDuplicates = false);
    HttpResponse getItems(size_t page, size_t size, char* where, bool includeFrozen = false);

    HttpResponse getVersion();
    HttpResponse getNewToken(const char* itemUuid);

    void setToken(const char* token);
};

#endif
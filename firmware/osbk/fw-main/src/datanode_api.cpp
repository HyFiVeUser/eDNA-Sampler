#include "datanode_api.h"

void DatanodeApi::setHeaders() {
    if (!http->hasHeader("Content-type")) {
        http->addHeader("Content-type", "application/json");
    }
    if (!http->hasHeader("Accept")) {
        http->addHeader("Accept", "application/json");
    }
    if (!http->hasHeader("DATA-API-KEY")) {
        http->addHeader("DATA-API-KEY", token);
    }
}

void DatanodeApi::setRequestUrl(const String& path) {
    String requestUrl = String(url);
    requestUrl.concat(path);
    if (!http->connected()) {
        ESP_LOGD(TAG, "Attempting to connect to datanode.");
        client->setInsecure();
        if (requestUrl.startsWith("https:")) {
            http->begin(*client, requestUrl);
        } else {
            http->begin(requestUrl);
        }
    } else {
        ESP_LOGD(TAG, "HttpClient was already connected.");
        http->setURL(requestUrl);
    }
    setHeaders();
}

String DatanodeApi::trimUrl(const String& url) {
    String ret = url;
    if (url.endsWith("/")) {
        ret = ret.substring(0, ret.lastIndexOf("/"));
    }
    return ret;
}

void DatanodeApi::addRequestParam(String& path, const char* key, const char* val) {
    if (path.indexOf('?') >= 0) {
        path.concat('&');
    } else {
        path.concat('?');
    }

    path.concat(key);
    path.concat('=');
    path.concat(val);
}

HttpResponse DatanodeApi::post(const String& path, const char* body) {
    HttpResponse resp;

    setRequestUrl(path);

    resp.code = http->POST(body);
    resp.payload = http->getString();
    return resp;
}

HttpResponse DatanodeApi::get(const String& path) {
    HttpResponse resp;

    ESP_LOGD(TAG, "Attempting GET %s at %s.", path.c_str(), url.c_str());

    setRequestUrl(path);

    resp.code = http->GET();
    resp.payload = http->getString();
    return resp;
}

HttpResponse DatanodeApi::postData(const char* body, bool newToken, bool ignoreDuplicates) {
    String path = DatanodeApi::Paths::DATA;

    addRequestParam(path, DatanodeApi::Params::NEW_TOKEN, newToken ? "true" : "false");
    addRequestParam(path, DatanodeApi::Params::IGNORE_DUPLICATES,
                    ignoreDuplicates ? "true" : "false");

    return post(path, body);
}

HttpResponse DatanodeApi::getItems(size_t page, size_t size, char* where, bool includeFrozen) {
    String path = DatanodeApi::Paths::ITEMS;

    addRequestParam(path, DatanodeApi::Params::PAGE, String(page).c_str());
    addRequestParam(path, DatanodeApi::Params::SIZE, String(size).c_str());
    addRequestParam(path, DatanodeApi::Params::WHERE, where);
    addRequestParam(path, DatanodeApi::Params::INCLUDE_FROZEN, includeFrozen ? "true" : "false");

    return get(path);
}

HttpResponse DatanodeApi::getVersion() {
    String path = DatanodeApi::Paths::VERSION;

    return get(path);
}

HttpResponse DatanodeApi::getNewToken(const char* itemUuid) {
    String path = DatanodeApi::Paths::NEW_TOKEN;

    addRequestParam(path, DatanodeApi::Params::ITEM_UUID, itemUuid);

    return get(path);
}

void DatanodeApi::setToken(const char* token_) {
    token = token_;
    http->addHeader("DATA_API_KEY", token);
}
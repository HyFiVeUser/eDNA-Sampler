#include <string>

#include "ble_collected_data_service.h"

#include "main.h"

// /** possible Error codes for the Response message */
enum class RespCodes : uint8_t {
    OK = 0,             // Acknowledge without an error
    UNKNOWN_COMMAND,    // the command-field was invalid
    INVALID_DATARANGE,  // if the requested datarange had an invalid format
    DATARANGE_TOO_BIG,  // if the number of datapoints requested at once was too big
    BUSY,
    SD_UNREACHABLE,
};

void PendingRequest::markPending(req_type pendingCmd) {
    pending = true;
    cmd = pendingCmd;
    deadline_ms = millis() + TIMEOUT_MS;
}

void PendingRequest::clearPending() {
    pending = false;
    deadline_ms = 0;
}

bool PendingRequest::pollWatchdog() {
    // handle wraparound by using signed diff
    return hasPending() && static_cast<int32_t>(millis() - deadline_ms) >= 0;
}

bool PendingRequest::hasPending() const {
    return pending;
}

req_type PendingRequest::getCmd() {
    return cmd;
}

// @TODO move to something like time-helpers.h
/**
 * Check that a string is a valid datarange. A dash between two numbers.
 *
 * @param range the string to check
 * @return true if valid, false otherwise
 */
bool CollectedData_Callbacks::checkDatarange(const String& range) {
    int dashPosition = range.indexOf('-');
    if (dashPosition == -1) {
        return false;  // no dash
    }
    const String start = range.substring(0, dashPosition);
    if (start.length() <= 0) {
        return false;
    }
    for (char c : start) {
        if (!isDigit(c)) {
            return false;
        }
    }
    const String end = range.substring(dashPosition + 1);
    if (end.length() <= 0) {
        return false;
    }
    for (char c : end) {
        if (!isDigit(c)) {
            return false;
        }
    }
    return true;
}

// @TODO move to something like time-helpers.h
/**
 * Parses an ISO-8601 time-duration into a time_t array.
 *
 * @param durationString the string to parse
 * @param durationArray array of length 7 is fileed with the numbers for each unit
 * @return 0 on success, 1 if format is wrong
 */
int CollectedData_Callbacks::parseDuration(const String& durationString, time_t* durationArray) {
    // to check if we are before or after the T letter
    bool isTime = false;
    // taking numerical digits until the next control character
    String numberBuf = "";
    for (char c : durationString) {
        // parsing the numberBuf for each control character or just adding new digits to the buf
        switch (c) {
            case 'P':
                isTime = false;
                break;
            case 'Y':
                durationArray[YEARS] = numberBuf.toInt();
                numberBuf = "";
                break;
            case 'M':
                if (!isTime) {
                    durationArray[MONTHS] = numberBuf.toInt();
                } else {
                    durationArray[MINUTES] = numberBuf.toInt();
                }
                numberBuf = "";
                break;
            case 'W':
                durationArray[WEEKS] = numberBuf.toInt();
                numberBuf = "";
                break;
            case 'D':
                durationArray[DAYS] = numberBuf.toInt();
                numberBuf = "";
                break;
            case 'T':
                isTime = true;
                numberBuf = "";
                break;
            case 'H':
                durationArray[HOURS] = numberBuf.toInt();
                numberBuf = "";
                break;
            case 'S':
                durationArray[SECONDS] = numberBuf.toInt();
                numberBuf = "";
                break;
            default:
                if (!isDigit(c)) {
                    return 1;  // invalid period format
                }
                numberBuf += c;
        }
    }
    return 0;
}

// @TODO move to something like time-helpers.h
/**
 * Parses a ISO-8601 timerange to the corresponding start- and end-time in unix-seconds.
 *
 * @param timerange the timerange string to parse
 * @param startEndArray array of length 2 for the start- (idx 0) and end-time (idx 1)
 * @return 0: success, 1: no slash for the duration, 2: need at least one absolute time, 3:
 * invalid period format
 */
int CollectedData_Callbacks::getTimeRange(const String& timerange, time_t* startEndArray) {
    String startStamp;
    String endStamp;
    int slashPosition;

    struct tm start;
    struct tm end;

    // find the slash and split into start and end
    slashPosition = timerange.indexOf('/');
    if (slashPosition == -1) {
        return 1;  // no slash found between start and end of the duration
    }
    startStamp = timerange.substring(0, slashPosition);
    endStamp = timerange.substring(slashPosition + 1);
    time_t duration[7] = {0};
    time_t additionalSeconds = 0;

    if (startStamp.startsWith("P")) {
        if (endStamp.startsWith("P")) {
            return 2;  // start and end are given as periods
        }
        // case period before end
        strptime(endStamp.c_str(), "%Y-%m-%dT%H:%M:%SZ", &end);
        if (parseDuration(startStamp, &duration[0]) != 0) {
            return 3;  // invalid period format
        }
        // handle years and months before conversion in seconds since epoch
        // so that they are actual months and years dependent on actual month and year length
        start = end;
        start.tm_year -= duration[YEARS];
        start.tm_mon -= duration[MONTHS];
        if (start.tm_mon < 0) {
            start.tm_mon += 12;
            start.tm_year -= 1;
        }
        // handle weeks(7 days), days(always 24h), hours, minutes and seconds after conversion
        // in unix time
        additionalSeconds -= duration[WEEKS] * (time_t)604800;
        additionalSeconds -= duration[DAYS] * (time_t)86400;
        additionalSeconds -= duration[HOURS] * (time_t)3600;
        additionalSeconds -= duration[MINUTES] * (time_t)60;
        additionalSeconds -= duration[SECONDS];
    } else if (endStamp.startsWith("P")) {
        // case start plus period
        strptime(startStamp.c_str(), "%Y-%m-%dT%H:%M:%SZ", &start);
        if (parseDuration(endStamp, &duration[0]) != 0) {
            return 3;  // invalid Period format
        }
        // handle years and months before conversion in seconds since epoch
        // so that they are actual months and years dependent on actual month and year length
        end = start;
        end.tm_year += duration[YEARS];
        end.tm_mon += duration[MONTHS];
        if (end.tm_mon > 11) {
            end.tm_mon -= 12;
            end.tm_year += 1;
        }
        // handle weeks(7 days), days(always 24h), hours, minutes and seconds after conversion
        // in unix time
        additionalSeconds += duration[WEEKS] * (time_t)604800;
        additionalSeconds += duration[DAYS] * (time_t)86400;
        additionalSeconds += duration[HOURS] * (time_t)3600;
        additionalSeconds += duration[MINUTES] * (time_t)60;
        additionalSeconds += duration[SECONDS];
    } else {
        // case start until end
        strptime(startStamp.c_str(), "%Y-%m-%dT%H:%M:%SZ", &start);
        strptime(endStamp.c_str(), "%Y-%m-%dT%H:%M:%SZ", &end);
    }

    startEndArray[0] = mktime(&start);
    startEndArray[1] = mktime(&end);
    if (additionalSeconds >= 0) {
        // if timerange was start plus period add seconds to end
        startEndArray[1] += additionalSeconds;
    } else {
        // if timerange was period until end subtract (additionalSeconds is negative) from start
        startEndArray[0] += additionalSeconds;
    }
    return 0;
}

String CollectedData_Callbacks::getFieldStripped(const String& msg, int start, int stop) {
    int end = msg.indexOf('\0', start);
    if (end >= 0) {
        end = min(end, stop);
    } else {
        end = stop;
    }

    return msg.substring(start, end);
}

void CollectedData_Callbacks::parseMessage(const String& msg, NimBLECharacteristic* chr) {
    // duProfiler.countTemp.btTaskProcessStart = now;
    // duProfiler.measTemp.btTaskProcessStart = now;

    static constexpr uint8_t max_datarange_sz = 21;  // todo define it also in the app

    const req_type request_type = (req_type)msg[0];

    const char* requestStr;
    switch (request_type) {
        case req_type::MGC:
            requestStr = "MGC";
            // duProfiler.countTemp.btReceiveCallback = millis();
            break;
        case req_type::MNC:
            requestStr = "MNC";
            // duProfiler.countTemp.btReceiveCallback = millis();
            break;
        case req_type::MGR:
            requestStr = "MGR";
            // duProfiler.measTemp.btReceiveCallback = millis();
            break;
        case req_type::MNR:
            requestStr = "MNR";
            // duProfiler.measTemp.btReceiveCallback = millis();
            break;
        default:
            requestStr = "undefined";
            break;
    }
    ESP_LOGI(TAG, "Received request. Request-type was %hhu(%s)", request_type, requestStr);

    // first byte always the same as the request
    // we use std::string here because it can handle embedded zero bytes
    std::string bt_response_str(1, (char)request_type);

    // decline if we have pending command
    if (pending->hasPending()) {
        bt_response_str.append(1, (char)RespCodes::BUSY);
        BleTransmit::sendResponse(bt_response_str, chr, current_connection_mtu);
        ESP_LOGW(TAG, "Declining request because there is already one pending.");
        return;
    }

    switch (request_type) {
        case req_type::MGC:
        case req_type::MNC: {
            // unsigned long now = millis();
            // duProfiler.countTemp.btTaskParsingComplete = now;
            // duProfiler.measTemp.btTaskParsingComplete = now;
            bool inc_old = request_type == req_type::MGC;

            measurement_count_request_t req = {.includeOld = inc_old};

            // duProfiler.countTemp.btRequestingSdTask = millis();
            bool ret = countRequest.request(countResponseQueue, req, 0);
            if (ret) {
                pending->markPending(request_type);
            } else {
                bt_response_str.append(1, (char)RespCodes::BUSY);
                BleTransmit::sendResponse(bt_response_str, chr, current_connection_mtu);
            }
            break;
        }
        case req_type::MGR:
        case req_type::MNR: {
            // unsigned long now = millis();
            // duProfiler.countTemp.btTaskParsingComplete = now;
            // duProfiler.measTemp.btTaskParsingComplete = now;
            const bool inc_old = request_type == req_type::MGR;

            const String& data_range = getFieldStripped(msg, 1, 1 + max_datarange_sz);
            if (!checkDatarange(data_range)) {
                bt_response_str.append(1, (char)RespCodes::INVALID_DATARANGE);
                BleTransmit::sendResponse(bt_response_str, chr, current_connection_mtu);
                break;
            }
            const auto dashPosition = data_range.indexOf('-');
            const uint64_t data_range_start = data_range.substring(0, dashPosition).toInt();
            const uint64_t data_range_end = data_range.substring(dashPosition + 1).toInt();
            // todo can  be deleted? as bluetooth supports  big packets
            if (data_range_end < data_range_start || data_range_end + 1 - data_range_start > 60) {
                bt_response_str.append(1, (char)RespCodes::DATARANGE_TOO_BIG);
                BleTransmit::sendResponse(bt_response_str, chr, current_connection_mtu);
                break;
            }

            const measurements_request_t& mes_req = {
                .includeOld = inc_old,
                .startIndex = data_range_start,
                .endIndex = data_range_end,
                .caller = bluetoothTask.getTaskHandle(),
            };
            // duProfiler.measTemp.btRequestingSdTask = millis();
            bool ret = measurementsRequest.request(measurementsResponseQueue, mes_req, 0);
            if (ret) {
                pending->markPending(request_type);
            } else {
                bt_response_str.append(1, (char)RespCodes::BUSY);
                BleTransmit::sendResponse(bt_response_str, chr, current_connection_mtu);
            }

            break;
        }
        default: {
            bt_response_str.append(1, (char)RespCodes::UNKNOWN_COMMAND);
            BleTransmit::sendResponse(bt_response_str, chr, current_connection_mtu);
            break;
        }
    }
}

void CollectedData_Callbacks::onWrite(NimBLECharacteristic* pCharacteristic,
                                      NimBLEConnInfo& connInfo) {
    ESP_LOGI(TAG, "New Measurement Service Request Received");
    ESP_LOGI(TAG, "Connection has MTU=%hu", connInfo.getMTU());
    current_connection_mtu = connInfo.getMTU();
    if (last_connection_mtu) {
        *last_connection_mtu = current_connection_mtu;
    }

    const std::string raw_packet = pCharacteristic->getValue();
    const auto status = sdCard_request_receiver.Process_incoming_Bytes(
        reinterpret_cast<const uint8_t*>(raw_packet.data()), raw_packet.size());

    // todo could also be lambdas
    if (status == Transfer_Packet_Receiver::Transfer_Status::Error_Detected) {
        // Reset State
    } else if (status == Transfer_Packet_Receiver::Transfer_Status::Finished) {
        parseMessage(sdCard_request_receiver.whole_content, pCharacteristic);
        sdCard_request_receiver.Reset();
    }
}

void BleCollectedDataService::addCharacteristic(NimBLECharacteristic** chr, const char* uuid,
                                                uint32_t props) {
    if (!*chr) {
        *chr = service->createCharacteristic(uuid, props);
    }
    if (!*chr) {
        ESP_LOGE(TAG, "Couldn't create characteristic");
    }
}

void BleCollectedDataService::setupCharacteristics() {
    addCharacteristic(&sdCard_chr, BLE_CDS_DATA_SD_CARD_CHR_UUID,
                      NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE);

    if (sdCard_chr) {
        sdCard_chr->setCallbacks(&sd_card_chr_cb);
    }
}

void BleCollectedDataService::respondCount(measurement_count_response_t resp) {
    req_type request_type = resp.includeOld ? req_type::MGC : req_type::MNC;
    std::string responseStr(1, (char)request_type);
    if (resp.status == storage_response_status::OK) {
        responseStr.append(std::to_string(resp.count));
    } else {
        responseStr.append(1, (char)RespCodes::SD_UNREACHABLE);
    }
    BleTransmit::sendResponse(responseStr, sdCard_chr, last_connection_mtu);
    pending.clearPending();
    // saving to know when bt-transmission is finished for workaround mark as sent
    if (resp.status == storage_response_status::OK) {
        lastCountResponse = resp.count;
    }
    // duProfiler.countTemp.btSendingResponseDone = millis();
    // duProfiler.saveCountResult();
}

void BleCollectedDataService::respondMeasurements(measurements_response_t resp) {
    req_type request_type = resp.includeOld ? req_type::MGR : req_type::MNR;
    std::string responseStr(1, (char)request_type);
    if (resp.status == storage_response_status::OK) {
        responseStr.append(std::to_string(resp.startIndex) + "-" + std::to_string(resp.endIndex) +
                           "/" + std::to_string(resp.allCount));
        responseStr.append(resp.measurements);

        // mark measurements as old if the last chunk in this request is
        // transmitted this is a workaround until the app sends explicit
        // confirmations of timeranges that are transmitted to the datanode
        if (resp.endIndex >= lastCountResponse - 1) {
            // this was the last chunk
            // get the time of the last transmitted datapoint and mark as sent
            // @TODO do correctly
            JsonDocument datapoints;
            deserializeJson(datapoints, resp.measurements);

            unixTimeAndMillis_t t =
                convertIsoToUnix(datapoints[datapoints.size() - 1]["timestamp"]);
            mark_sent_request_t markSentRequest = {
                .endTime = t.seconds,
            };
            markSentRequestSender.send(markSentRequest, 100);
        }
    } else {
        responseStr.append(1, (char)RespCodes::SD_UNREACHABLE);
    }
    BleTransmit::sendResponse(responseStr, sdCard_chr, last_connection_mtu);
    pending.clearPending();
}

void BleCollectedDataService::pollPending() {
    if (pending.pollWatchdog()) {
        std::string responseStr(1, (char)pending.getCmd());
        responseStr.append(1, (char)RespCodes::BUSY);
        BleTransmit::sendResponse(responseStr, sdCard_chr, last_connection_mtu);
        pending.clearPending();
    }
}

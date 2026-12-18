# Measurement storage on sd-card
All access to the sd-card is is done by the SdCardHandlerTask.

## What works:
- New measurements from the xSdMeasurementQueue are written to the sd-card as csv-files.
- Other tasks can request the count of only new or all measurements.
- Other tasks can request a chunk of, again only new or all measurements.
- Other tasks can mark all measurements up to the last one that was transmitted as old.
- The bluetooth task already does these things on request from the app.
    - Since the app does not explicitly confirm measurements "uploaded". The bluetooth task marks measurements as "old" if the last chunk for the current transmission is requested by the app as a temporary workaround.
    - Since the app uses the MGC and MNC ("get all count" and "get new count") correctly but uses the MGR ("get all in range") even if only new values are requested by the user (which should be MNR "get new in range"), the module responds with only new values on a MGR request if the last count-request was for only new values as a workaround.

## What doesn't work:
- Log of time updates while measuring.
- simultaneous uploads through the network- or bluetooth-task could cause confusion what is marked as old.
- mark as sent doesn't search for the time provided, it assumes the last datapoint, that was sent out by the task.

## File structure:
The sd-card contains a directory called "measurements" which contains the all the data. Measurements are stored in files called data000.csv (counting up: data001.csv ...). They are limited to 4GiB by the FAT-filesystem. The folder also contains a positions.csv file which saves the file where new data shall be appended, and the position (file and row in the file) where the "new" data starts for quicker access.

## Task interface:
The sd-card task has three queues for requests:

    xMeasurementRequestsQueue
    xMeasurementCountRequestsQueue
    xMarkSentRequestsQueue

These queues handle requests for
- a chunk of measurements (new or all)
- the number of measurements (new or all)
- marking what was sent as "old".

A request for each of these queues is a different struct:

    typedef struct measurements_request_s{
        bool includeOld;
        int startIndex;
        int endIndex;
        TaskHandle_t caller;
    } measurements_request_t;
    
    typedef struct measurement_count_request_s{
        bool includeOld;
    } measurement_count_request_t;

    typedef struct mark_sent_request_s{
        time_t endTime;
    } mark_sent_request_t;

The task responds to a measurements- and a measurements-count-request with one of the following response-structs in the given resposeQueue:

    typedef struct measurements_response_s{
        char* measurements;
        int startIndex;
        int endIndex;
        int allCount;
    } measurements_response_t;

    typedef struct measurement_count_response_s{
        int count;
    } measurement_count_response_t;

## Planned improvements:
- make the data recoverable that is now deleted on a sensor-lib change, or at least warn the user, that data is deleted
- improve the mark-as-sent feature
- log time-updates between measurements


## Possible considerations open questions:
- queue measurements from the imcu-task to the sd card in files instead of ram to not loose them on poweroff?
#ifndef COMMUNICATION_REQUEST_RESPONSE_H
#define COMMUNICATION_REQUEST_RESPONSE_H

#include "queues.h"

/**
 * Struct for a request message that does not require dynamic memory allocation.
 */
template <typename REQ_TYPE, typename RESP_TYPE>
struct SimpleRequest {
    /** The request itself. */
    REQ_TYPE content;

    /** The sender for the response queue. */
    SimpleQueueSender<RESP_TYPE> responseSender = SimpleQueueSender<RESP_TYPE>(nullptr);
};

template <typename REQ_TYPE, typename RESP_TYPE>
class SimpleRequestSender;

/**
 * Request queue for datatypes that do not use heap allocated memory.
 *
 * @tparam REQ_TYPE Type of the request to be sent through the queue.
 * @tparam RESP_TYPE Type of the response to be sent through the queue.
 */
template <typename REQ_TYPE, typename RESP_TYPE>
class SimpleRequestQueue {
   private:
    SimpleQueue<SimpleRequest<REQ_TYPE, RESP_TYPE>> requestQueue;

    friend class SimpleRequestSender<REQ_TYPE, RESP_TYPE>;

   public:
    SimpleRequestQueue(const size_t queueSize = 10, const bool forcePsRam = false)
        : requestQueue(queueSize, forcePsRam) {}

    /**
     * Receive a request from the queue.
     *
     * @param requestMsg Pointer to the SimpleRequest struct to put the request in.
     * @return True if the request was received successfully, false otherwise.
     */
    bool receive(SimpleRequest<REQ_TYPE, RESP_TYPE>* requestMsg,
                 const TickType_t timeoutMs = Communication::NO_TIMEOUT) {
        return requestQueue.receive(requestMsg, timeoutMs);
    }

    /**
     * Wait until a request is in the queue or the function times out.available.
     *
     * @return True if there is a message in the queue, false if we timed out.
     */
    bool wait(const TickType_t timeoutMs = Communication::NO_TIMEOUT) {
        SimpleRequest<REQ_TYPE, RESP_TYPE> tmp;
        return requestQueue.peek(&tmp, timeoutMs);
    }

    void reset() {
        requestQueue.reset();
    }

    /**
     * Get the number of requests in the queue.
     */
    size_t available() {
        return requestQueue.available();
    }

    size_t freeSlots() {
        return requestQueue.freeSlots();
    }

    bool isFull() {
        return requestQueue.isFull();
    }

    bool isEmpty() {
        return requestQueue.isEmpty();
    }
};

/**
 * Sender side of the SimpleRequestQueue class.
 *
 * @tparam REQ_TYPE Type of the request to be sent through the queue.
 * @tparam RESP_TYPE Type of the response to be sent through the queue.
 */
template <typename REQ_TYPE, typename RESP_TYPE>
class SimpleRequestSender {
   private:
    SimpleRequestQueue<REQ_TYPE, RESP_TYPE>* receiver;
    SimpleQueueSender<SimpleRequest<REQ_TYPE, RESP_TYPE>> simpleSender;

   public:
    SimpleRequestSender(SimpleRequestQueue<REQ_TYPE, RESP_TYPE>* receiver)
        : receiver(receiver), simpleSender(&(receiver->requestQueue)) {}

    /**
     * Send a request to the queue.
     *
     * @param respQueue Pointer to the response queue to send the response to.
     * @param req The request to be sent.
     * @return True if the request was sent successfully, false otherwise.
     */
    bool request(SimpleQueue<RESP_TYPE>* respQueue, const REQ_TYPE& req,
                 const TickType_t timeoutMs = Communication::NO_TIMEOUT) {
        SimpleRequest<REQ_TYPE, RESP_TYPE> requestMsg;
        requestMsg.content = req;
        requestMsg.responseSender = SimpleQueueSender<RESP_TYPE>(respQueue);

        return simpleSender.send(requestMsg, timeoutMs);
    }

    /**
     * Send a request to the queue and wait for the response.
     *
     * @param resp Pointer to the object where the response will be stored.
     * @param req The request to be sent.
     * @return True if the request was sent successfully and the response was received, false
     * otherwise.
     */
    bool requestAndWait(RESP_TYPE* resp, const REQ_TYPE& req,
                        const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                        const bool forceRespQueueInPsRam = false) {
        // Create a response queue and send the request
        SimpleQueue<RESP_TYPE> responseQueue(1, forceRespQueueInPsRam);
        unsigned long start = millis();
        bool ret = request(&responseQueue, req, timeoutMs);
        unsigned long end = millis();

        if (!ret) {
            return false;
        }

        // If we have no timeout wait for the response indefinetely
        if (timeoutMs == Communication::NO_TIMEOUT) {
            return responseQueue.receive(resp, Communication::NO_TIMEOUT);
        }

        // Otherwise wait the time remaining from timeoutMs for the response
        TickType_t elapsed;
        if (end >= start) {
            elapsed = end - start;
        } else {
            elapsed = (0xFFFFFFFF - start) + end;
        }

        if (elapsed > timeoutMs) {
            return false;
        }

        return responseQueue.receive(resp, timeoutMs - elapsed);
    }

    void reset() {
        receiver->reset();
    }

    size_t freeSlots() {
        return receiver->freeSlots();
    }

    bool isFull() {
        return receiver->isFull();
    }

    bool isEmpty() {
        return receiver->isEmpty();
    }
};

/**
 * Struct for a request message that requires dynamic memory allocation.
 */
template <typename REQ_TYPE, typename RESP_TYPE>
struct DynamicRequest {
    REQ_TYPE* content;
    DynamicQueueSender<RESP_TYPE> responseSender = DynamicQueueSender<RESP_TYPE>(nullptr);
};

template <typename REQ_TYPE, typename RESP_TYPE>
class DynamicRequestSender;

/**
 * Request queue for datatypes that use heap allocated memory.
 *
 * The queue takes ownership of the messages and the receiver-side deletes them.
 *
 * @tparam REQ_TYPE Type of the request to be sent through the queue.
 * @tparam RESP_TYPE Type of the response to be sent through the response queue.
 */
template <typename REQ_TYPE, typename RESP_TYPE>
class DynamicRequestQueue {
   private:
    SimpleQueue<DynamicRequest<REQ_TYPE, RESP_TYPE>> requestQueue;

    // friend class the sender side of the queue so it has access to the requestQueue
    // and create a simpleSender
    friend class DynamicRequestSender<REQ_TYPE, RESP_TYPE>;

    /** Delete the message in the queue because FreeRTOS doesn't do it automatically. */
    void deleteAllMsgs() {
        DynamicRequest<REQ_TYPE, RESP_TYPE> requestMsg;
        while (requestQueue.available()) {
            requestQueue.receive(&requestMsg, 0);
            delete requestMsg.content;
        }
    }

   public:
    DynamicRequestQueue(const size_t queueSize = 10, const bool forcePsRam = false)
        : requestQueue(queueSize, forcePsRam) {}

    ~DynamicRequestQueue() {
        deleteAllMsgs();
    }

    /**
     * Receive a request from the queue.
     *
     * @param requestMsg Pointer to the DynamicRequest struct to put the request in.
     * @return True if the request was received successfully, false otherwise.
     */
    bool receive(DynamicRequest<REQ_TYPE, RESP_TYPE>* requestMsg,
                 const TickType_t timeoutMs = Communication::NO_TIMEOUT) {
        return requestQueue.receive(requestMsg, timeoutMs);
    }

    /**
     * Wait until a request is in the queue or the function times out.available.
     *
     * @return True if there is a message in the queue, false if we timed out.
     */
    bool wait(const TickType_t timeoutMs = Communication::NO_TIMEOUT) {
        DynamicRequest<REQ_TYPE, RESP_TYPE> tmp;
        return requestQueue.peek(&tmp, timeoutMs);
    }

    /**
     * Reset the queue to its initial empty state.
     *
     * This will delete all messages in the queue.
     */
    void reset() {
        deleteAllMsgs();
        requestQueue.reset();
    }

    size_t available() {
        return requestQueue.available();
    }

    size_t freeSlots() {
        return requestQueue.freeSlots();
    }

    bool isFull() {
        return requestQueue.isFull();
    }

    bool isEmpty() {
        return requestQueue.isEmpty();
    }
};

/**
 * Sender side of the DynamicRequestQueue class.
 *
 * @tparam REQ_TYPE Type of the request to be sent through the queue.
 * @tparam RESP_TYPE Type of the response to be sent through the response queue.
 */
template <typename REQ_TYPE, typename RESP_TYPE>
class DynamicRequestSender {
   private:
    /** Pointer to the DynamicRequestQueue that is the receiver. */
    DynamicRequestQueue<REQ_TYPE, RESP_TYPE>* receiver;

    /** Sender to the SimpleQueue that the receiver is using. */
    SimpleQueueSender<DynamicRequest<REQ_TYPE, RESP_TYPE>> simpleSender;

   public:
    DynamicRequestSender(DynamicRequestQueue<REQ_TYPE, RESP_TYPE>* receiver)
        : receiver(receiver), simpleSender(&(receiver->requestQueue)) {}

    /**
     * Send a request to the queue.
     *
     * The request is passed as a pointer to the queue. The queue takes ownership of the request and
     * the receiver-side deletes it.
     *
     * @param respQueue Pointer to the response queue to send the response to.
     * @param req The request to be sent.
     * @return True if the request was sent successfully, false otherwise.
     */
    bool request(DynamicQueue<RESP_TYPE>* respQueue, REQ_TYPE* req,
                 const TickType_t timeoutMs = Communication::NO_TIMEOUT) {
        DynamicRequest<REQ_TYPE, RESP_TYPE> requestMsg;
        requestMsg.content = req;
        requestMsg.responseSender = DynamicQueueSender<RESP_TYPE>(respQueue);

        return simpleSender.send(requestMsg, timeoutMs);
    }

    /**
     * Send a request to the queue.
     *
     * The request is passed as a rvalue reference. The queue takes ownership of the request and
     * the receiver-side deletes it.
     *
     * @param respQueue Pointer to the response queue to send the response to.
     * @param req The request to be sent as an rvalue reference for std::moveing it into the queue.
     * @return True if the request was sent successfully, false otherwise.
     */
    bool request(DynamicQueue<RESP_TYPE>* respQueue, REQ_TYPE&& req,
                 const TickType_t timeoutMs = Communication::NO_TIMEOUT) {
        REQ_TYPE* reqPtr = new REQ_TYPE(std::move(req));

        bool ret = request(respQueue, reqPtr, timeoutMs);
        if (!ret) {
            delete reqPtr;
        }

        return ret;
    }

    /**
     * Send a request to the queue and wait for the response.
     *
     * The request is passed as a pointer to the queue. The queue takes ownership of the request and
     * the receiver-side deletes it.
     *
     * @param resp Pointer to the object where the response will be stored.
     * @param req The request to be sent.
     * @return True if the request was sent successfully and the response was received, false
     * otherwise.
     */
    bool requestAndWait(RESP_TYPE** resp, REQ_TYPE* req,
                        const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                        const bool forceRespQueueInPsRam = false) {
        // Create a response queue and send the request
        DynamicQueue<RESP_TYPE> responseQueue(1, forceRespQueueInPsRam);
        unsigned long start = millis();
        bool ret = request(&responseQueue, req, timeoutMs);
        unsigned long end = millis();

        if (!ret) {
            return false;
        }

        // If we have no timeout wait for the response indefinetely
        if (timeoutMs == Communication::NO_TIMEOUT) {
            return responseQueue.receive(resp, Communication::NO_TIMEOUT);
        }

        // Otherwise wait the time remaining from timeoutMs for the response
        TickType_t elapsed;
        if (end >= start) {
            elapsed = end - start;
        } else {
            elapsed = (0xFFFFFFFF - start) + end;
        }

        if (elapsed > timeoutMs) {
            return false;
        }

        return responseQueue.receive(resp, timeoutMs - elapsed);
    }

    /**
     * Send a request to the queue and wait for the response.
     *
     * The request is passed as a rvalue reference. The queue takes ownership of the request and
     * the receiver-side deletes it.
     *
     * @param resp Pointer to the object where the response will be stored.
     * @param req The request to be sent as an rvalue reference for std::moveing it into the queue.
     * @return True if the request was sent successfully and the response was received, false
     * otherwise.
     */
    bool requestAndWait(RESP_TYPE& resp, REQ_TYPE&& req,
                        const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                        const bool forceRespQueueInPsRam = false) {
        // Create a response queue and send the request
        DynamicQueue<RESP_TYPE> responseQueue(1, forceRespQueueInPsRam);
        unsigned long start = millis();
        bool ret = request(&responseQueue, std::move(req), timeoutMs);
        unsigned long end = millis();

        if (!ret) {
            return false;
        }

        // If we have no timeout wait for the response indefinetely
        if (timeoutMs == Communication::NO_TIMEOUT) {
            return responseQueue.receive(resp, Communication::NO_TIMEOUT);
        }

        // Otherwise wait the time remaining from timeoutMs for the response
        TickType_t elapsed;
        if (end >= start) {
            elapsed = end - start;
        } else {
            elapsed = (0xFFFFFFFF - start) + end;
        }

        if (elapsed > timeoutMs) {
            return false;
        }

        return responseQueue.receive(resp, timeoutMs - elapsed);
    }

    /**
     * Reset the queue to its initial empty state.
     *
     * This will delete all messages in the queue.
     */
    void reset() {
        receiver->reset();
    }

    size_t freeSlots() {
        return receiver->freeSlots();
    }

    bool isFull() {
        return receiver->isFull();
    }

    bool isEmpty() {
        return receiver->isEmpty();
    }
};

#endif
#ifndef COMMUNICATION_QUEUES_H
#define COMMUNICATION_QUEUES_H

#include <Arduino.h>

/** Namespace for constants/helpers regarding communication classes */
namespace Communication {
/** Constant for letting functions run without timeout */
constexpr TickType_t NO_TIMEOUT = portMAX_DELAY;
}  // namespace Communication

/**
 * Minimal wrapper for FreeRTOS queues.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the queue.
 */
template <typename MSG_TYPE>
class QueueWrapper {
   private:
    uint8_t* mem = nullptr;
    QueueHandle_t queueBase;

    TickType_t getTimeoutTicks(const TickType_t timeoutMs) {
        // Convert milliseconds to ticks for FreeRTOS, but keep the NO_TIMEOUT constant as is.
        if (timeoutMs == Communication::NO_TIMEOUT) {
            return Communication::NO_TIMEOUT;
        }
        return timeoutMs / portTICK_PERIOD_MS;
    }

   public:
    QueueWrapper(const size_t queueSize = 10, const bool forcePsRam = false) {
        if (!forcePsRam) {
            queueBase = xQueueCreate(queueSize, sizeof(MSG_TYPE));
        } else {
            mem = (uint8_t*)heap_caps_malloc(sizeof(StaticQueue_t) + queueSize * sizeof(MSG_TYPE),
                                             MALLOC_CAP_SPIRAM);
            queueBase = xQueueCreateStatic(queueSize, sizeof(MSG_TYPE), mem + sizeof(StaticQueue_t),
                                           (StaticQueue_t*)mem);
        }
    }

    ~QueueWrapper() {
        if (queueBase) {
            vQueueDelete(queueBase);
            queueBase = nullptr;
        }
        if (mem) {
            free(mem);
            mem = nullptr;
        }
    }

    /**
     * Send a message to the queue.
     */
    bool send(const MSG_TYPE& msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        if (!queueBase) {
            return false;
        }
        if (fromInterrupt) {
            return xQueueSendFromISR(queueBase, &msg, nullptr) == pdTRUE;
        }
        const TickType_t ticks = getTimeoutTicks(timeoutMs);
        return xQueueSend(queueBase, &msg, ticks) == pdTRUE;
    }

    /**
     * Send a message to the front of the queue.
     */
    bool sendPrioritized(const MSG_TYPE& msg,
                         const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                         const bool fromInterrupt = false) {
        if (!queueBase) {
            return false;
        }
        if (fromInterrupt) {
            return xQueueSendToFrontFromISR(queueBase, &msg, nullptr) == pdTRUE;
        }
        const TickType_t ticks = getTimeoutTicks(timeoutMs);
        return xQueueSendToFront(queueBase, &msg, ticks) == pdTRUE;
    }

    /**
     * Overwrite the message in the queue.
     *
     * @note This should only be called on queues of length 1.
     */
    bool overwrite(const MSG_TYPE& msg, const bool fromInterrupt = false) {
        if (!queueBase) {
            return false;
        }
        if (fromInterrupt) {
            return xQueueOverwriteFromISR(queueBase, &msg, nullptr) == pdTRUE;
        }
        return xQueueOverwrite(queueBase, &msg) == pdTRUE;
    }

    /**
     * Receive a message from the queue.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was received successfully, false otherwise.
     */
    bool receive(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                 const bool fromInterrupt = false) {
        if (!queueBase) {
            return false;
        }
        if (fromInterrupt) {
            return xQueueReceiveFromISR(queueBase, msg, nullptr) == pdTRUE;
        }
        const TickType_t ticks = getTimeoutTicks(timeoutMs);
        return xQueueReceive(queueBase, msg, ticks) == pdTRUE;
    }

    /**
     * Peek a message from the queue without removing it.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was peeked successfully, false otherwise.
     */
    bool peek(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        if (!queueBase) {
            return false;
        }
        if (fromInterrupt) {
            return xQueuePeekFromISR(queueBase, msg) == pdTRUE;
        }
        const TickType_t ticks = getTimeoutTicks(timeoutMs);
        return xQueuePeek(queueBase, msg, ticks) == pdTRUE;
    }

    /**
     * Reset the queue to its initial empty state.
     */
    void reset() {
        if (queueBase) {
            xQueueReset(queueBase);
        }
    }

    /**
     * Get the number of messages in the queue.
     */
    size_t available(const bool fromInterrupt = false) {
        if (!queueBase) {
            return 0;
        }
        if (fromInterrupt) {
            return uxQueueMessagesWaitingFromISR(queueBase);
        }
        return uxQueueMessagesWaiting(queueBase);
    }

    /**
     * Get the number of free slots in the queue.
     */
    size_t freeSlots() {
        if (!queueBase) {
            return 0;
        }
        return uxQueueSpacesAvailable(queueBase);
    }

    /**
     * Check if the queue is full.
     */
    bool isFull(const bool fromInterrupt = false) {
        if (fromInterrupt) {
            if (!queueBase) {
                return false;
            }
            return xQueueIsQueueFullFromISR(queueBase) == pdTRUE;
        }
        return freeSlots() == 0;
    }

    /**
     * Check if the queue is empty.
     */
    bool isEmpty(const bool fromInterrupt = false) {
        if (fromInterrupt) {
            if (!queueBase) {
                return false;
            }
            return xQueueIsQueueEmptyFromISR(queueBase) == pdTRUE;
        }
        return available() == 0;
    }
};

template <typename MSG_TYPE>
class SimpleQueueSender;

/**
 * Queue for simple datatypes, that don't allocate memory on the heap.
 *
 * This class is only the receiver side of the queue. The sender side is implemented in the
 * SimpleQueueSender class.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the queue.
 */
template <typename MSG_TYPE>
class SimpleQueue {
   private:
    QueueWrapper<MSG_TYPE> queueBase;

    // friend class the sender side of the queue so it has access to the queueBase
    friend class SimpleQueueSender<MSG_TYPE>;

   public:
    SimpleQueue(const size_t queueSize = 10, const bool forcePsRam = false)
        : queueBase(queueSize, forcePsRam) {}

    /**
     * Receive a message from the queue.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was received successfully, false otherwise.
     */
    bool receive(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                 const bool fromInterrupt = false) {
        return queueBase.receive(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Peek a message from the queue without removing it.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was peeked successfully, false otherwise.
     */
    bool peek(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        return queueBase.peek(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Reset the queue to its initial empty state.
     */
    void reset() {
        queueBase.reset();
    }

    /**
     * Get the number of messages in the queue.
     */
    size_t available(const bool fromInterrupt = false) {
        return queueBase.available(fromInterrupt);
    }

    size_t freeSlots() {
        return queueBase.freeSlots();
    }

    bool isFull(const bool fromInterrupt = false) {
        return queueBase.isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return queueBase.isEmpty(fromInterrupt);
    }
};

/**
 * Sender side of the SimpleQueue class.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the queue.
 */
template <typename MSG_TYPE>
class SimpleQueueSender {
   private:
    SimpleQueue<MSG_TYPE>* receiver;

   public:
    SimpleQueueSender(SimpleQueue<MSG_TYPE>* receiver) : receiver(receiver) {}

    /**
     * Send a message to the queue.
     */
    bool send(const MSG_TYPE& msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        return receiver->queueBase.send(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Send a message to the front of the queue.
     */
    bool sendPrioritized(const MSG_TYPE& msg,
                         const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                         const bool fromInterrupt = false) {
        return receiver->queueBase.sendPrioritized(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Reset the queue to its initial empty state.
     */
    void reset() {
        receiver->reset();
    }

    size_t freeSlots() {
        return receiver->freeSlots();
    }

    bool isFull(const bool fromInterrupt = false) {
        return receiver->isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return receiver->isEmpty(fromInterrupt);
    }
};

template <typename MSG_TYPE>
class DynamicQueueSender;

/**
 * Queue for dynamic datatypes, that allocate memory on the heap.
 *
 * Messages are passed as pointers to the queue. The queue takes ownership of the messages and the
 * receiver-side deletes them.
 * This class is only the receiver side of the queue. The sender side is implemented in the
 * DynamicQueueSender class.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the queue.
 */
template <typename MSG_TYPE>
class DynamicQueue {
   private:
    SimpleQueue<MSG_TYPE*> queueBase;

    // friend class the sender side of the queue so it has access to the queueBase and create a
    // simpleSender
    friend class DynamicQueueSender<MSG_TYPE>;

    void deleteAllMsgs() {
        // Delete all messages in the queue because FreeRTOS doesn't do this automatically.
        MSG_TYPE* msgPtr = nullptr;
        while (queueBase.available()) {
            queueBase.receive(&msgPtr, 0);
            delete msgPtr;
        }
    }

   public:
    DynamicQueue(const size_t queueSize = 10, const bool forcePsRam = false)
        : queueBase(queueSize, forcePsRam) {}

    ~DynamicQueue() {
        deleteAllMsgs();
    }

    /**
     * Receive a message from the queue.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was received successfully, false otherwise.
     * @note The calling code takes responsibility for deleting the message after use.
     */
    bool receive(MSG_TYPE** msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                 const bool fromInterrupt = false) {
        return queueBase.receive(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Receive a message from the queue.
     *
     * @param msg Reference to the object to put the message in.
     * @return True if the message was received successfully, false otherwise.
     * @note The calling code takes responsibility for deleting the message after use.
     */
    bool receive(MSG_TYPE& msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                 const bool fromInterrupt = false) {
        MSG_TYPE* msgPtr = nullptr;
        // receive the message
        bool ret = receive(&msgPtr, timeoutMs, fromInterrupt);
        // and move it into the reference the calling code gave us
        if (ret) {
            msg = std::move(*msgPtr);
            delete msgPtr;
        }
        return ret;
    }

    /**
     * Reset the queue to its initial empty state.
     *
     * This will delete all messages in the queue.
     */
    void reset() {
        deleteAllMsgs();
        queueBase.reset();
    }

    size_t available(const bool fromInterrupt = false) {
        return queueBase.available(fromInterrupt);
    }

    size_t freeSlots() {
        return queueBase.freeSlots();
    }

    bool isFull(const bool fromInterrupt = false) {
        return queueBase.isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return queueBase.isEmpty(fromInterrupt);
    }
};

/**
 * Sender side of the DynamicQueue class.
 *
 * Messages are passed as pointers to the queue. The queue takes ownership of the messages and the
 * receiver-side deletes them.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the queue.
 */
template <typename MSG_TYPE>
class DynamicQueueSender {
   private:
    /** Pointer to the receiver side DynamicQueue object to perform the reset with deletes. */
    DynamicQueue<MSG_TYPE>* receiver;

    /** Sender for the simple queue, that the DynamicQueue-receiver uses. */
    SimpleQueueSender<MSG_TYPE*> simpleSender;

   public:
    DynamicQueueSender(DynamicQueue<MSG_TYPE>* receiver)
        : receiver(receiver), simpleSender(&(receiver->queueBase)) {}

    /**
     * Send a message to the queue.
     *
     * The message is passed as a pointer to the queue. The queue takes ownership of the message and
     * the receiver-side deletes it.
     *
     * @param msg Pointer to the message to be sent.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool send(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        return simpleSender.send(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Send a message to the queue.
     *
     * The message is passed as a rvalue reference. The queue takes ownership of the message and
     * the receiver-side deletes it.
     *
     * @param msg Message to be sent is an rvalue reference for std::moveing it into the queue.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool send(MSG_TYPE&& msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        // Create a new message on the heap and move the content into it.
        MSG_TYPE* msgPtr = new MSG_TYPE(std::move(msg));

        bool ret = send(msgPtr, timeoutMs, fromInterrupt);

        // If the message was not sent, delete it to avoid memory leaks.
        if (!ret) {
            delete msgPtr;
        }
        return ret;
    }

    /**
     * Send a message to the front of the queue.
     *
     * The message is passed as a pointer to the queue. The queue takes ownership of the message and
     * the receiver-side deletes it.
     *
     * @param msg Pointer to the message to be sent.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool sendPrioritized(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                         const bool fromInterrupt = false) {
        return simpleSender.sendPrioritized(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Send a message to the front of the queue.
     *
     * The message is passed as a rvalue reference. The queue takes ownership of the message and
     * the receiver-side deletes it.
     *
     * @param msg Message to be sent is an rvalue reference for std::moveing it into the queue.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool sendPrioritized(MSG_TYPE&& msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                         const bool fromInterrupt = false) {
        // Create a new message on the heap and move the content into it.
        MSG_TYPE* msgPtr = new MSG_TYPE(std::move(msg));

        bool ret = sendPrioritized(msgPtr, timeoutMs, fromInterrupt);

        // If the message was not sent, delete it to avoid memory leaks.
        if (!ret) {
            delete msgPtr;
        }

        return ret;
    }

    void reset() {
        receiver->reset();
    }

    size_t freeSlots() {
        return receiver->freeSlots();
    }

    bool isFull(const bool fromInterrupt = false) {
        return receiver->isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return receiver->isEmpty(fromInterrupt);
    }
};

#endif
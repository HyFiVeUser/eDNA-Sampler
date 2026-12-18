#ifndef COMMUNICATION_MAILBOXES_H
#define COMMUNICATION_MAILBOXES_H

#include "queues.h"

template <typename MSG_TYPE>
class SimpleMailboxSender;

/**
 * A Mailbox using a SimpleQueue with a size of 1.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the mailbox.
 */
template <typename MSG_TYPE>
class SimpleMailbox {
   private:
    QueueWrapper<MSG_TYPE> queueBase;

    // friend class the sender side of the mailbox so it has access to the queueBase
    friend class SimpleMailboxSender<MSG_TYPE>;

   public:
    SimpleMailbox(const bool forcePsRam = false) : queueBase(1, forcePsRam) {}

    /**
     * Receive a message from the mailbox.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was received successfully, false otherwise.
     */
    bool receive(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                 const bool fromInterrupt = false) {
        return queueBase.receive(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Peek a message from the mailbox without removing it.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was peeked successfully, false otherwise.
     */
    bool peek(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        return queueBase.peek(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Reset the mailbox to its initial empty state.
     */
    void reset() {
        queueBase.reset();
    }

    bool isFull(const bool fromInterrupt = false) {
        return queueBase.isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return queueBase.isEmpty(fromInterrupt);
    }
};

/**
 * A sender for the SimpleMailbox class.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the mailbox.
 */
template <typename MSG_TYPE>
class SimpleMailboxSender {
   private:
    SimpleMailbox<MSG_TYPE>* receiver;

   public:
    SimpleMailboxSender(SimpleMailbox<MSG_TYPE>* receiver) : receiver(receiver) {}

    /**
     * Send a message to the mailbox.
     *
     * @param msg Message to be sent.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool send(const MSG_TYPE& msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        return receiver->queueBase.send(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Send a message to the mailbox and overwrite the existing message if the mailbox is full.
     *
     * @param msg Message to be sent.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool overwrite(const MSG_TYPE& msg, const bool fromInterrupt = false) {
        return receiver->queueBase.overwrite(msg, fromInterrupt);
    }

    void reset() {
        receiver->reset();
    }

    bool isFull(const bool fromInterrupt = false) {
        return receiver->isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return receiver->isEmpty(fromInterrupt);
    }
};

template <typename MSG_TYPE>
class DynamicMailboxSender;

/**
 * A mailbox for datatypes that use heap allocated memory.
 *
 * The mailbox takes ownership of the messages and the receiver-side deletes them.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the mailbox.
 */
template <typename MSG_TYPE>
class DynamicMailbox {
   private:
    SimpleMailbox<MSG_TYPE*> queueBase;

    // friend class the sender side of the mailbox so it has access to the queueBase
    friend class DynamicMailboxSender<MSG_TYPE>;

    /** Delete the message in the queue because FreeRTOS doesn't do it automatically. */
    void deleteAllMsgs() {
        MSG_TYPE* msgPtr = nullptr;
        if (queueBase.isFull()) {
            queueBase.receive(&msgPtr, 0);
            delete msgPtr;
        }
    }

   public:
    DynamicMailbox(const bool forcePsRam = false) : queueBase(forcePsRam) {}

    /**
     * Receive a message from the mailbox.
     *
     * The calling code is responsible for deleting the message after use.
     *
     * @param msg Pointer to the object to put the message in.
     * @return True if the message was received successfully, false otherwise.
     */
    bool receive(MSG_TYPE** msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                 const bool fromInterrupt = false) {
        return queueBase.receive(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Receive a message from the mailbox.
     *
     * The calling code is responsible for deleting the message after use.
     *
     * @param msg Reference to the object to put the message in.
     * @return True if the message was received successfully, false otherwise.
     */
    bool receive(MSG_TYPE& msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
                 const bool fromInterrupt = false) {
        MSG_TYPE* msgPtr = nullptr;
        // receive the message from the queue
        bool ret = receive(&msgPtr, timeoutMs, fromInterrupt);
        // if the message was received, move the content into the reference and delete the pointer
        if (ret) {
            msg = std::move(*msgPtr);
            delete msgPtr;
        }
        return ret;
    }

    /**
     * Reset the mailbox to its initial empty state.
     *
     * This will delete all messages in the mailbox.
     */
    void reset() {
        deleteAllMsgs();
        queueBase.reset();
    }

    bool isFull(const bool fromInterrupt = false) {
        return queueBase.isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return queueBase.isEmpty(fromInterrupt);
    }
};

/**
 * A sender for the DynamicMailbox class.
 *
 * The mailbox takes ownership of the messages and the receiver-side deletes them.
 *
 * @tparam MSG_TYPE Type of the message to be sent through the mailbox.
 */
template <typename MSG_TYPE>
class DynamicMailboxSender {
   private:
    DynamicMailbox<MSG_TYPE>* receiver;
    SimpleMailboxSender<MSG_TYPE*> simpleSender;

   public:
    DynamicMailboxSender(DynamicMailbox<MSG_TYPE>* receiver)
        : receiver(receiver), simpleSender(&(receiver->queueBase)) {}

    /**
     * Send a message to the mailbox.
     *
     * The message is passed as a pointer to the mailbox. The mailbox takes ownership of the
     * message and the receiver-side deletes it.
     *
     * @param msg Pointer to the message to be sent.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool send(MSG_TYPE* msg, const TickType_t timeoutMs = Communication::NO_TIMEOUT,
              const bool fromInterrupt = false) {
        return simpleSender.send(msg, timeoutMs, fromInterrupt);
    }

    /**
     * Send a message to the mailbox.
     *
     * The message is passed as a rvalue reference. The mailbox takes ownership of the message and
     * the receiver-side deletes it.
     *
     * @param msg Message to be sent is an rvalue reference for std::moveing it into the mailbox.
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
     * Send a message to the mailbox and overwrite the existing message if the mailbox is full.
     *
     * The message is passed as a pointer to the mailbox. The mailbox takes ownership of the message
     * and the receiver-side deletes it.
     *
     * @param msg Pointer to the message to be sent.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool overwrite(MSG_TYPE* msg, const bool fromInterrupt = false) {
        receiver->deleteAllMsgs();
        return simpleSender.overwrite(msg, fromInterrupt);
    }

    /**
     * Send a message to the mailbox and overwrite the existing message if the mailbox is full.
     *
     * The message is passed as a rvalue reference. The mailbox takes ownership of the message and
     * the receiver-side deletes it.
     *
     * @param msg Message to be sent is an rvalue reference for std::moveing it into the mailbox.
     * @return True if the message was sent successfully, false otherwise.
     */
    bool overwrite(MSG_TYPE&& msg, const bool fromInterrupt = false) {
        // Create a new message on the heap and move the content into it.
        MSG_TYPE* msgPtr = new MSG_TYPE(std::move(msg));

        bool ret = overwrite(msgPtr, fromInterrupt);

        // If the message was not sent, delete it to avoid memory leaks.
        if (!ret) {
            delete msgPtr;
        }
        return ret;
    }

    void reset() {
        receiver->reset();
    }

    bool isFull(const bool fromInterrupt = false) {
        return receiver->isFull(fromInterrupt);
    }

    bool isEmpty(const bool fromInterrupt = false) {
        return receiver->isEmpty(fromInterrupt);
    }
};

#endif
#include "unity.h"
#include "communication/queues.h"
#include "communication/mailboxes.h"
#include "communication/request_response.h"

void setUp(void) {}

void tearDown(void) {}

/*
 * Simple Queue Tests
 */

void test_simple_queue_send_receive() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_EQUAL(QUEUE_SIZE - 1, sender.freeSlots());

    int receivedMsg;
    bool ret = queue.receive(&receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(msg, receivedMsg);
    TEST_ASSERT_EQUAL(QUEUE_SIZE, queue.freeSlots());
}

void test_simple_queue_send_receive_psram() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE, true);
    SimpleQueueSender<int> sender(&queue);

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_EQUAL(QUEUE_SIZE - 1, sender.freeSlots());

    int receivedMsg;
    bool ret = queue.receive(&receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(msg, receivedMsg);
    TEST_ASSERT_EQUAL(QUEUE_SIZE, queue.freeSlots());
}

void test_simple_queue_send_prioritized() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);

    int msg1 = 42;
    int msg2 = 84;
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.sendPrioritized(msg2, 10));

    int receivedMsg;
    TEST_ASSERT_TRUE(queue.receive(&receivedMsg, 10));
    TEST_ASSERT_EQUAL(msg2, receivedMsg);

    TEST_ASSERT_TRUE(queue.receive(&receivedMsg, 10));
    TEST_ASSERT_EQUAL(msg1, receivedMsg);
}

void test_simple_queue_peek() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));

    int peekedMsg;
    TEST_ASSERT_TRUE(queue.peek(&peekedMsg, 10));
    TEST_ASSERT_EQUAL(msg, peekedMsg);
}

void test_simple_queue_reset() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_EQUAL(QUEUE_SIZE - 1, queue.freeSlots());

    queue.reset();
    TEST_ASSERT_EQUAL(QUEUE_SIZE, queue.freeSlots());
}

void test_simple_queue_available() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);

    int msg1 = 42;
    int msg2 = 84;
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.send(msg2, 10));

    TEST_ASSERT_EQUAL(2, queue.available());
}

void test_simple_queue_free_slots() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);
    TEST_ASSERT_EQUAL(QUEUE_SIZE, queue.freeSlots());

    int msg1 = 42;
    int msg2 = 84;
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.send(msg2, 10));

    TEST_ASSERT_EQUAL(QUEUE_SIZE - 2, queue.freeSlots());
}

void test_simple_queue_is_full() {
    constexpr size_t QUEUE_SIZE = 2;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);
    TEST_ASSERT_FALSE(queue.isFull());

    int msg1 = 42;
    int msg2 = 84;
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.send(msg2, 10));

    TEST_ASSERT_TRUE(queue.isFull());
}

void test_simple_queue_is_empty() {
    constexpr size_t QUEUE_SIZE = 10;
    SimpleQueue<int> queue(QUEUE_SIZE);
    SimpleQueueSender<int> sender(&queue);
    TEST_ASSERT_TRUE(queue.isEmpty());

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_FALSE(queue.isEmpty());
}

/*
 * Simple Mailbox Tests
 */

void test_simple_mailbox_send_receive() {
    SimpleMailbox<int> mailbox;
    SimpleMailboxSender<int> sender(&mailbox);

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));

    int receivedMsg;
    bool ret = mailbox.receive(&receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(msg, receivedMsg);
}

void test_simple_mailbox_overwrite() {
    SimpleMailbox<int> mailbox;
    SimpleMailboxSender<int> sender(&mailbox);

    int msg1 = 42;
    int msg2 = 84;
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.overwrite(msg2, 10));

    int receivedMsg;
    bool ret = mailbox.receive(&receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(msg2, receivedMsg);
}

void test_simple_mailbox_peek() {
    SimpleMailbox<int> mailbox;
    SimpleMailboxSender<int> sender(&mailbox);

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));

    int peekedMsg;
    TEST_ASSERT_TRUE(mailbox.peek(&peekedMsg, 10));
    TEST_ASSERT_EQUAL(msg, peekedMsg);
}

void test_simple_mailbox_reset() {
    SimpleMailbox<int> mailbox;
    SimpleMailboxSender<int> sender(&mailbox);

    int msg = 42;
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_TRUE(mailbox.isFull());

    mailbox.reset();
    TEST_ASSERT_TRUE(mailbox.isEmpty());
}

/*
 * Dynamic Queue Tests
 */

void test_dynamic_queue_send_receive() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<int> queue(QUEUE_SIZE);
    DynamicQueueSender<int> sender(&queue);

    int* msg = new int(42);
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_EQUAL(QUEUE_SIZE - 1, queue.freeSlots());

    int* receivedMsg;
    bool ret = queue.receive(&receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(*msg, *receivedMsg);
    TEST_ASSERT_EQUAL(msg, receivedMsg);
    delete receivedMsg;
}

void test_dynamic_queue_send_receive_move() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<String> queue(QUEUE_SIZE);
    DynamicQueueSender<String> sender(&queue);

    String msg = "Hello, World!";
    String msgCopy = msg;  // Copy the string for checking later
    TEST_ASSERT_TRUE(sender.send(std::move(msg), 10));
    TEST_ASSERT_EQUAL(QUEUE_SIZE - 1, queue.freeSlots());

    String receivedMsg;
    bool ret = queue.receive(receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(receivedMsg.equals(msgCopy));
}

void test_dynamic_queue_send_receive_move_from_pointer() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<String> queue(QUEUE_SIZE);
    DynamicQueueSender<String> sender(&queue);

    String* msg = new String("Hello, World!");
    String msgCopy = String(*msg);  // Copy the string for checking later
    TEST_ASSERT_TRUE(sender.send(std::move(*msg), 10));
    delete msg;
    TEST_ASSERT_EQUAL(QUEUE_SIZE - 1, queue.freeSlots());

    String receivedMsg;
    bool ret = queue.receive(receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(receivedMsg.equals(msgCopy));
}

void test_dynamic_queue_send_prioritized() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<int> queue(QUEUE_SIZE);
    DynamicQueueSender<int> sender(&queue);

    int* msg1 = new int(42);
    int* msg2 = new int(84);
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.sendPrioritized(msg2, 10));

    int* receivedMsg;
    TEST_ASSERT_TRUE(queue.receive(&receivedMsg, 10));
    TEST_ASSERT_EQUAL(*msg2, *receivedMsg);
    delete receivedMsg;

    TEST_ASSERT_TRUE(queue.receive(&receivedMsg, 10));
    TEST_ASSERT_EQUAL(*msg1, *receivedMsg);
    delete receivedMsg;
}

void test_dynamic_queue_send_prioritized_move() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<String> queue(QUEUE_SIZE);
    DynamicQueueSender<String> sender(&queue);

    String msg1 = "Hello, World!";
    String msg2 = "Goodbye, World!";
    TEST_ASSERT_TRUE(sender.send(std::move(msg1), 10));
    TEST_ASSERT_TRUE(sender.sendPrioritized(std::move(msg2), 10));

    String receivedMsg;
    TEST_ASSERT_TRUE(queue.receive(receivedMsg, 10));
    TEST_ASSERT_TRUE(receivedMsg.equals("Goodbye, World!"));

    TEST_ASSERT_TRUE(queue.receive(receivedMsg, 10));
    TEST_ASSERT_TRUE(receivedMsg.equals("Hello, World!"));
}

void test_dynamic_queue_reset() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<int> queue(QUEUE_SIZE);
    DynamicQueueSender<int> sender(&queue);

    int* msg = new int(42);
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_EQUAL(QUEUE_SIZE - 1, queue.freeSlots());

    queue.reset();
    TEST_ASSERT_EQUAL(QUEUE_SIZE, queue.freeSlots());
}

void test_dynamic_queue_available() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<int> queue(QUEUE_SIZE);
    DynamicQueueSender<int> sender(&queue);

    int* msg1 = new int(42);
    int* msg2 = new int(84);
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.send(msg2, 10));

    TEST_ASSERT_EQUAL(2, queue.available());
    queue.reset();
}

void test_dynamic_queue_free_slots() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<int> queue(QUEUE_SIZE);
    TEST_ASSERT_EQUAL(QUEUE_SIZE, queue.freeSlots());
    DynamicQueueSender<int> sender(&queue);

    int* msg1 = new int(42);
    int* msg2 = new int(84);
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.send(msg2, 10));

    TEST_ASSERT_EQUAL(QUEUE_SIZE - 2, queue.freeSlots());
}

void test_dynamic_queue_is_full() {
    constexpr size_t QUEUE_SIZE = 2;
    DynamicQueue<int> queue(QUEUE_SIZE);
    TEST_ASSERT_FALSE(queue.isFull());
    DynamicQueueSender<int> sender(&queue);

    int* msg1 = new int(42);
    int* msg2 = new int(84);
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.send(msg2, 10));

    TEST_ASSERT_TRUE(queue.isFull());
}

void test_dynamic_queue_is_empty() {
    constexpr size_t QUEUE_SIZE = 10;
    DynamicQueue<int> queue(QUEUE_SIZE);
    TEST_ASSERT_TRUE(queue.isEmpty());
    DynamicQueueSender<int> sender(&queue);

    int* msg = new int(42);
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_FALSE(queue.isEmpty());
}

/*
 * Dynamic Mailbox Tests
 */
void test_dynamic_mailbox_send_receive() {
    DynamicMailbox<int> mailbox;
    DynamicMailboxSender<int> sender(&mailbox);

    int* msg = new int(42);
    TEST_ASSERT_TRUE(sender.send(msg, 10));

    int* receivedMsg;
    bool ret = mailbox.receive(&receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(*msg, *receivedMsg);
    delete receivedMsg;
}

void test_dynamic_mailbox_send_receive_move() {
    DynamicMailbox<String> mailbox;
    DynamicMailboxSender<String> sender(&mailbox);

    String msg = "Hello, World!";
    String msgCopy = msg;  // Copy the string for checking later
    TEST_ASSERT_TRUE(sender.send(std::move(msg), 10));

    String receivedMsg;
    bool ret = mailbox.receive(receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(receivedMsg.equals(msgCopy));
}

void test_dynamic_mailbox_overwrite() {
    DynamicMailbox<int> mailbox;
    DynamicMailboxSender<int> sender(&mailbox);

    int* msg1 = new int(42);
    int* msg2 = new int(84);
    TEST_ASSERT_TRUE(sender.send(msg1, 10));
    TEST_ASSERT_TRUE(sender.overwrite(msg2, 10));

    int* receivedMsg;
    bool ret = mailbox.receive(&receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(*msg2, *receivedMsg);
    delete receivedMsg;
}

void test_dynamic_mailbox_overwrite_move() {
    DynamicMailbox<String> mailbox;
    DynamicMailboxSender<String> sender(&mailbox);

    String msg1 = "Hello, World!";
    String msg2 = "Goodbye, World!";
    TEST_ASSERT_TRUE(sender.send(std::move(msg1), 10));
    TEST_ASSERT_TRUE(sender.overwrite(std::move(msg2), 10));

    String receivedMsg;
    bool ret = mailbox.receive(receivedMsg, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(receivedMsg.equals("Goodbye, World!"));
}

void test_dynamic_mailbox_reset() {
    DynamicMailbox<int> mailbox;
    DynamicMailboxSender<int> sender(&mailbox);

    int* msg = new int(42);
    TEST_ASSERT_TRUE(sender.send(msg, 10));
    TEST_ASSERT_TRUE(mailbox.isFull());

    mailbox.reset();
    TEST_ASSERT_TRUE(mailbox.isEmpty());
}

/*
 * Simple Request Queue Tests
 */
void test_simple_request_queue_request_receive() {
    SimpleRequestQueue<int, int> reqQueue(10);
    SimpleRequestSender<int, int> requester(&reqQueue);

    int req = 5;
    SimpleQueue<int> respQueue;
    bool ret = requester.request(&respQueue, req, 10);
    TEST_ASSERT_TRUE(ret);

    SimpleRequest<int, int> requestStruct;
    ret = reqQueue.receive(&requestStruct, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(req, requestStruct.content);

    int resp = 10;
    TEST_ASSERT_TRUE(requestStruct.responseSender.send(resp, 10));

    int receivedResp;
    ret = respQueue.receive(&receivedResp, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(resp, receivedResp);
}

void simpleResponseTask(void* param) {
    SimpleRequestQueue<int, int>* reqQueue = (SimpleRequestQueue<int, int>*)param;
    SimpleRequest<int, int> req;
    reqQueue->receive(&req, 1000);
    req.responseSender.send(req.content + 1, 10);
    vTaskDelete(NULL);
}

void test_simple_request_queue_request_and_wait() {
    SimpleRequestQueue<int, int> reqQueue(10);
    SimpleRequestSender<int, int> requester(&reqQueue);

    xTaskCreate(simpleResponseTask, "ResponseTask", 2048, (void*)&reqQueue, 1, NULL);

    int req = 5;
    int resp = 0;
    bool ret = requester.requestAndWait(&resp, req, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_EQUAL(req + 1, resp);
}

void test_simple_request_queue_request_and_wait_timeout() {
    SimpleRequestQueue<int, int> reqQueue(10);
    SimpleRequestSender<int, int> requester(&reqQueue);

    int req = 5;
    int resp = 0;
    bool ret = requester.requestAndWait(&resp, req, 10);
    TEST_ASSERT_FALSE(ret);
}

void test_simple_request_queue_reset() {
    SimpleRequestQueue<int, int> reqQueue(10);
    SimpleRequestSender<int, int> requester(&reqQueue);

    int req = 5;
    SimpleQueue<int> respQueue;
    TEST_ASSERT_TRUE(requester.request(&respQueue, req, 10));
    TEST_ASSERT_EQUAL(9, reqQueue.freeSlots());

    reqQueue.reset();
    TEST_ASSERT_EQUAL(10, reqQueue.freeSlots());
}

void test_simple_request_queue_available() {
    SimpleRequestQueue<int, int> reqQueue(10);
    SimpleRequestSender<int, int> requester(&reqQueue);

    int req1 = 5;
    int req2 = 10;
    SimpleQueue<int> respQueue1, respQueue2;
    TEST_ASSERT_TRUE(requester.request(&respQueue1, req1, 10));
    TEST_ASSERT_TRUE(requester.request(&respQueue2, req2, 10));

    TEST_ASSERT_EQUAL(2, reqQueue.available());
}

void test_simple_request_queue_free_slots() {
    SimpleRequestQueue<int, int> reqQueue(10);
    TEST_ASSERT_EQUAL(10, reqQueue.freeSlots());
    SimpleRequestSender<int, int> requester(&reqQueue);

    int req1 = 5;
    int req2 = 10;
    SimpleQueue<int> respQueue1, respQueue2;
    TEST_ASSERT_TRUE(requester.request(&respQueue1, req1, 10));
    TEST_ASSERT_TRUE(requester.request(&respQueue2, req2, 10));

    TEST_ASSERT_EQUAL(8, reqQueue.freeSlots());
}

void test_simple_request_queue_is_full() {
    SimpleRequestQueue<int, int> reqQueue(2);
    TEST_ASSERT_FALSE(reqQueue.isFull());
    SimpleRequestSender<int, int> requester(&reqQueue);

    int req1 = 5;
    int req2 = 10;
    SimpleQueue<int> respQueue1, respQueue2;
    TEST_ASSERT_TRUE(requester.request(&respQueue1, req1, 10));
    TEST_ASSERT_TRUE(requester.request(&respQueue2, req2, 10));

    TEST_ASSERT_TRUE(reqQueue.isFull());
}

void test_simple_request_queue_is_empty() {
    SimpleRequestQueue<int, int> reqQueue(10);
    TEST_ASSERT_TRUE(reqQueue.isEmpty());
    SimpleRequestSender<int, int> requester(&reqQueue);

    int req = 5;
    SimpleQueue<int> respQueue;
    TEST_ASSERT_TRUE(requester.request(&respQueue, req, 10));
    TEST_ASSERT_FALSE(reqQueue.isEmpty());
}

/*
 * Dynamic Request Queue Tests
 */

void test_dynamic_request_queue_request_receive() {
    DynamicRequestQueue<String, String> reqQueue(10);
    DynamicRequestSender<String, String> requester(&reqQueue);

    String* req = new String("Hello, World!");
    DynamicQueue<String> respQueue;
    bool ret = requester.request(&respQueue, req, 10);
    TEST_ASSERT_TRUE(ret);

    DynamicRequest<String, String> requestStruct;
    ret = reqQueue.receive(&requestStruct, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(req->equals(*(requestStruct.content)));
    delete requestStruct.content;

    String* resp = new String("Goodbye, World!");
    TEST_ASSERT_TRUE(requestStruct.responseSender.send(resp, 10));

    String* receivedResp;
    ret = respQueue.receive(&receivedResp, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(resp->equals(*receivedResp));
}

void test_dynamic_request_queue_request_receive_move() {
    DynamicRequestQueue<String, String> reqQueue(10);
    DynamicRequestSender<String, String> requester(&reqQueue);

    String req = "Hello, World!";
    DynamicQueue<String> respQueue;
    bool ret = requester.request(&respQueue, std::move(req), 10);
    TEST_ASSERT_TRUE(ret);

    DynamicRequest<String, String> requestStruct;
    ret = reqQueue.receive(&requestStruct, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(requestStruct.content->equals("Hello, World!"));
    delete requestStruct.content;

    String resp = "Goodbye, World!";
    TEST_ASSERT_TRUE(requestStruct.responseSender.send(std::move(resp), 10));

    String receivedResp;
    ret = respQueue.receive(receivedResp, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(receivedResp.equals("Goodbye, World!"));
}

void dynamicResponseTask(void* param) {
    DynamicRequestQueue<String, String>* reqQueue = (DynamicRequestQueue<String, String>*)param;
    DynamicRequest<String, String> req;
    reqQueue->receive(&req, 1000);
    req.responseSender.send(new String(*req.content), 10);
    delete req.content;
    vTaskDelete(NULL);
}

void test_dynamic_request_queue_request_and_wait() {
    DynamicRequestQueue<String, String> reqQueue(10);
    DynamicRequestSender<String, String> requester(&reqQueue);

    xTaskCreate(dynamicResponseTask, "ResponseTask", 2048, (void*)&reqQueue, 1, NULL);

    String* req = new String("Hello, World!");
    String* resp;
    bool ret = requester.requestAndWait(&resp, req, 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(resp->equals("Hello, World!"));
    delete resp;
}

void test_dynamic_request_queue_request_and_wait_move() {
    DynamicRequestQueue<String, String> reqQueue(10);
    DynamicRequestSender<String, String> requester(&reqQueue);

    xTaskCreate(dynamicResponseTask, "ResponseTask", 2048, (void*)&reqQueue, 1, NULL);

    String req = "Hello, World!";
    String resp;
    bool ret = requester.requestAndWait(resp, std::move(req), 10);
    TEST_ASSERT_TRUE(ret);
    TEST_ASSERT_TRUE(resp.equals("Hello, World!"));
}

void test_dynamic_request_queue_reset() {
    DynamicRequestQueue<String, String> reqQueue(10);
    DynamicRequestSender<String, String> requester(&reqQueue);

    String* req = new String("Hello, World!");
    DynamicQueue<String> respQueue;
    TEST_ASSERT_TRUE(requester.request(&respQueue, req, 10));
    TEST_ASSERT_EQUAL(9, reqQueue.freeSlots());

    reqQueue.reset();
    TEST_ASSERT_EQUAL(10, reqQueue.freeSlots());
}

void test_dynamic_request_queue_available() {
    DynamicRequestQueue<String, String> reqQueue(10);
    DynamicRequestSender<String, String> requester(&reqQueue);

    String* req1 = new String("Hello, World!");
    String* req2 = new String("Goodbye, World!");
    DynamicQueue<String> respQueue1, respQueue2;
    TEST_ASSERT_TRUE(requester.request(&respQueue1, req1, 10));
    TEST_ASSERT_TRUE(requester.request(&respQueue2, req2, 10));

    TEST_ASSERT_EQUAL(2, reqQueue.available());
}

void test_dynamic_request_queue_free_slots() {
    DynamicRequestQueue<String, String> reqQueue(10);
    TEST_ASSERT_EQUAL(10, reqQueue.freeSlots());
    DynamicRequestSender<String, String> requester(&reqQueue);

    String* req1 = new String("Hello, World!");
    String* req2 = new String("Goodbye, World!");
    DynamicQueue<String> respQueue1, respQueue2;
    TEST_ASSERT_TRUE(requester.request(&respQueue1, req1, 10));
    TEST_ASSERT_TRUE(requester.request(&respQueue2, req2, 10));

    TEST_ASSERT_EQUAL(8, reqQueue.freeSlots());
}

void test_dynamic_request_queue_is_full() {
    DynamicRequestQueue<String, String> reqQueue(2);
    TEST_ASSERT_FALSE(reqQueue.isFull());
    DynamicRequestSender<String, String> requester(&reqQueue);

    String* req1 = new String("Hello, World!");
    String* req2 = new String("Goodbye, World!");
    DynamicQueue<String> respQueue1, respQueue2;
    TEST_ASSERT_TRUE(requester.request(&respQueue1, req1, 10));
    TEST_ASSERT_TRUE(requester.request(&respQueue2, req2, 10));

    TEST_ASSERT_TRUE(reqQueue.isFull());
}

void test_dynamic_request_queue_is_empty() {
    DynamicRequestQueue<String, String> reqQueue(10);
    TEST_ASSERT_TRUE(reqQueue.isEmpty());
    DynamicRequestSender<String, String> requester(&reqQueue);

    String* req = new String("Hello, World!");
    DynamicQueue<String> respQueue;
    TEST_ASSERT_TRUE(requester.request(&respQueue, req, 10));
    TEST_ASSERT_FALSE(reqQueue.isEmpty());
}

void setup() {
    delay(2000);

    UNITY_BEGIN();

    // simple queue
    RUN_TEST(test_simple_queue_send_receive);
    RUN_TEST(test_simple_queue_send_receive_psram);
    RUN_TEST(test_simple_queue_send_prioritized);
    RUN_TEST(test_simple_queue_peek);
    RUN_TEST(test_simple_queue_reset);
    RUN_TEST(test_simple_queue_available);
    RUN_TEST(test_simple_queue_free_slots);
    RUN_TEST(test_simple_queue_is_full);
    RUN_TEST(test_simple_queue_is_empty);

    // simple mailbox
    RUN_TEST(test_simple_mailbox_send_receive);
    RUN_TEST(test_simple_mailbox_overwrite);
    RUN_TEST(test_simple_mailbox_peek);
    RUN_TEST(test_simple_mailbox_reset);

    // dynamic queue
    RUN_TEST(test_dynamic_queue_send_receive);
    RUN_TEST(test_dynamic_queue_send_receive_move);
    RUN_TEST(test_dynamic_queue_send_receive_move_from_pointer);
    RUN_TEST(test_dynamic_queue_send_prioritized);
    RUN_TEST(test_dynamic_queue_send_prioritized_move);
    RUN_TEST(test_dynamic_queue_reset);
    RUN_TEST(test_dynamic_queue_available);
    RUN_TEST(test_dynamic_queue_free_slots);
    RUN_TEST(test_dynamic_queue_is_full);
    RUN_TEST(test_dynamic_queue_is_empty);

    // dynamic mailbox
    RUN_TEST(test_dynamic_mailbox_send_receive);
    RUN_TEST(test_dynamic_mailbox_send_receive_move);
    RUN_TEST(test_dynamic_mailbox_overwrite);
    RUN_TEST(test_dynamic_mailbox_overwrite_move);
    RUN_TEST(test_dynamic_mailbox_reset);

    // simple request queue
    RUN_TEST(test_simple_request_queue_request_receive);
    RUN_TEST(test_simple_request_queue_request_and_wait);
    RUN_TEST(test_simple_request_queue_request_and_wait_timeout);
    RUN_TEST(test_simple_request_queue_reset);
    RUN_TEST(test_simple_request_queue_available);
    RUN_TEST(test_simple_request_queue_free_slots);
    RUN_TEST(test_simple_request_queue_is_full);
    RUN_TEST(test_simple_request_queue_is_empty);

    // dynamic request queue
    RUN_TEST(test_dynamic_request_queue_request_receive);
    RUN_TEST(test_dynamic_request_queue_request_receive_move);
    RUN_TEST(test_dynamic_request_queue_request_and_wait);
    RUN_TEST(test_dynamic_request_queue_request_and_wait_move);
    RUN_TEST(test_dynamic_request_queue_reset);
    RUN_TEST(test_dynamic_request_queue_available);
    RUN_TEST(test_dynamic_request_queue_free_slots);
    RUN_TEST(test_dynamic_request_queue_is_full);
    RUN_TEST(test_dynamic_request_queue_is_empty);
    UNITY_END();
}

void loop() {}
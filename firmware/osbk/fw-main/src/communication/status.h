#ifndef STATUS_H
#define STATUS_H

#include <Arduino.h>
#include "mailboxes.h"

template <typename STATUS_TYPE>
class Status {
   public:
    Status(STATUS_TYPE status):statusMailbox(), statusSender(&statusMailbox) {
        statusSender.send(status);
    }
    void set(STATUS_TYPE status){
        statusSender.overwrite(status);
    }
    STATUS_TYPE get(){
        STATUS_TYPE status;
        statusMailbox.peek(&status, 0);
        return status;
    }

   private:    
   
    SimpleMailbox<STATUS_TYPE> statusMailbox;
    SimpleMailboxSender<STATUS_TYPE> statusSender;

};

#endif
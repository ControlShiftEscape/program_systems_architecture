#pragma once

class Request;

class RequestHandler {
public:
    virtual ~RequestHandler() = default;

    virtual void onServed(const Request& req, double finishTime) = 0;
};
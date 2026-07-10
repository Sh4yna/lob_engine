#pragma once
#include <cstdint>

enum class Side {BUY, SELL};
enum class Action {ADD,MODIFY,CANCEL};
using Price=int32_t;
using Quantity=int32_t;
using OrderId=int64_t;
struct Order {
 OrderId id;
 Price price;
 Quantity qty;
 Side side;
 uint64_t timestamp;

 Order* next;
 Order* prev;
};

struct Trade {
    uint64_t timestamp;
    OrderId buyer_id;
    OrderId seller_id;
    Price match_price;
    Quantity match_qty;
};
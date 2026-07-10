#pragma once
#include "types.hpp"
#include "metrics.hpp"
#include <vector>
#include <map>
class MatchingEngine{
    public:
    MatchingEngine(size_t max_active_orders,LatencyRecorder& recorder);


    void process_add(OrderId id, Side side, Price price, Quantity qty, uint64_t timestamp);
    void process_cancel(OrderId id, uint64_t timestamp);
    void process_modify(OrderId id, Price new_price, Quantity new_qty, uint64_t timestamp);

    void print_book_snapshot() const;
    const std::vector<Trade>& get_trades() const;

    private:
    std::vector<Trade> trade_log;
    std::vector<Order> order_arena;
    std::vector<size_t> free_list;
    std::vector<Order*> lookup_table;
    std::map<Price, std::pair<Order*, Order*>> bids; //price->{head,tail}
    std::map<Price, std::pair<Order*, Order*>> asks;
    void execute_trade(Order* resting_order,Order* incoming_order, Quantity match_qty);
    LatencyRecorder& latency_recorder;
};
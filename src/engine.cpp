#include "engine.hpp"
#include <iostream>
#include <map>
#include <stdexcept>

MatchingEngine::MatchingEngine(size_t max_orders,LatencyRecorder& recorder): latency_recorder(recorder){
    order_arena.resize(max_orders);
    //free_list.reserve(max_orders); //TRY: commenting out
    for(size_t i=max_orders;i>0;i--){
        free_list.push_back(i-1);
    }
    lookup_table.resize(max_orders + 1, nullptr);
    trade_log.reserve(max_orders * 2); //TRY: commenting out
}
void MatchingEngine::process_add(OrderId id, Side side, Price price, Quantity qty, uint64_t timestamp) {
    uint64_t arrival_cycles = latency_recorder.get_hardware_cycles();
    if (free_list.empty()) {
        throw std::runtime_error("Order arena exhausted!");
    }

    Quantity remaining_qty=qty;
 
    if(side==Side::BUY){
        auto it=asks.begin(); //goes from lowest to highest ask
        while(it!=asks.end() && remaining_qty>0){
        if(price<it->first){
            break; //we are done looking
        }
        Order* cur=it->second.first;
        while(cur && remaining_qty>0){
            Order tmp{id, price, 0, side, timestamp, nullptr, nullptr};
            if(remaining_qty<cur->qty){ //Trade is finished
                execute_trade(cur, &tmp, remaining_qty);
                latency_recorder.record_delta(arrival_cycles, latency_recorder.get_hardware_cycles());
                cur->qty -= remaining_qty;
                remaining_qty = 0;
                break;
            }
            else{  //delete this entry
                Quantity match_qty=cur->qty;
                execute_trade(cur,&tmp,match_qty);
                latency_recorder.record_delta(arrival_cycles, latency_recorder.get_hardware_cycles());
                remaining_qty-=match_qty;
                Order* nxt_order=cur->next;
                process_cancel(cur->id,timestamp);
                cur=nxt_order;
            }
        }
        if(it->second.first==nullptr){//whole price is wiped out
            it=asks.erase(it); //erase this price level from asks map
        } 
        //else break; //TRY: commenting out
    }

    }
    else{ //selling logic
        auto it=bids.rbegin();
        while(it!=bids.rend() && remaining_qty>0){
            if(price>it->first) break;
            Order* cur=it->second.first;
            while(cur && remaining_qty>0){
                Order tmp{id, price, 0, side, timestamp, nullptr, nullptr};
                if(remaining_qty<cur->qty){ //Trade is finished
                    execute_trade(cur, &tmp, remaining_qty);
                    latency_recorder.record_delta(arrival_cycles, latency_recorder.get_hardware_cycles());
                    cur->qty -= remaining_qty;
                    remaining_qty = 0;
                    break;
                }
                else{  //delete this entry
                    Quantity match_qty=cur->qty;
                    execute_trade(cur,&tmp,match_qty);
                    latency_recorder.record_delta(arrival_cycles, latency_recorder.get_hardware_cycles());
                    remaining_qty-=match_qty;
                    Order* nxt_order=cur->next;
                    process_cancel(cur->id,timestamp);
                    cur=nxt_order;
                }
            }
            if(it->second.first==nullptr) it = decltype(it)(bids.erase(std::next(it).base()));
            //else break; //TRY: commenting out
        }

    }
    if(remaining_qty==0) return;
    size_t arena_index = free_list.back();
    free_list.pop_back();

    Order* new_order = &order_arena[arena_index];
    new_order->id = id;
    new_order->side = side;
    new_order->price = price;
    new_order->qty = remaining_qty; 
    new_order->timestamp = timestamp;
    new_order->next = nullptr;
    new_order->prev = nullptr;

    if (id >= lookup_table.size()) {
        lookup_table.resize(id * 2, nullptr);
    }
    lookup_table[id] = new_order; //update lookup table

    auto& book_side = (side == Side::BUY) ? bids : asks;
    auto& level = book_side[price]; 

    if (level.first == nullptr) {
        level.first = new_order;
        level.second = new_order;
    } else {
        new_order->prev = level.second; //add to the tail of the price's LL
        level.second->next = new_order;
        level.second = new_order;
    }

}
void MatchingEngine::process_cancel(OrderId id, uint64_t timestamp) {
    if (id >= lookup_table.size()) {
        return; 
    }
    Order* target = lookup_table[id];
    if(target==nullptr) return;
    auto& book_side = (target->side == Side::BUY) ? bids : asks;
    auto& level = book_side[target->price];

    if(target->prev){
        target->prev->next=target->next;
    }
    else level.first=target->next;
    if(target->next){
        target->next->prev=target->prev;
    }
    else level.second=target->prev;

    size_t arena_index = target - order_arena.data();
    free_list.push_back(arena_index);

    lookup_table[id] = nullptr;

}
void MatchingEngine::process_modify(OrderId id, Price new_price, Quantity new_qty, uint64_t timestamp) {
    if(id>=lookup_table.size()) return;
    Order* target=lookup_table[id];
    if(target==nullptr) return;
    if(target->price==new_price && new_qty<=target->qty) target->qty=new_qty;
    else {
        Side original_side=target->side;
        process_cancel(id,timestamp);
        process_add(id,original_side,new_price,new_qty,timestamp);
    }

}
void MatchingEngine::execute_trade(Order* resting_order, Order* incoming_order, Quantity match_qty) {
    Trade trade;
    trade.timestamp=incoming_order->timestamp;
    trade.match_price=resting_order->price;
    trade.match_qty=match_qty;
    if(incoming_order->side==Side::BUY){
        trade.buyer_id=incoming_order->id;
        trade.seller_id=resting_order->id;
    }
    else{
        trade.buyer_id=resting_order->id;
        trade.seller_id=incoming_order->id;        
    }
    trade_log.push_back(trade);
}

const std::vector<Trade>& MatchingEngine::get_trades() const {
    return trade_log;
}

void MatchingEngine::print_book_snapshot() const {
    std::cout<<"ORDER BOOK \n";
    
    for (auto it = asks.rbegin(); it != asks.rend(); ++it) {
        Quantity total_qty = 0;
        int order_count = 0;
        Order* current = it->second.first;
        while (current) {
            total_qty += current->qty;
            order_count++;
            current = current->next;
        }
        
        std::cout << "ASK | Price: " << it->first 
                  << " | Qty: " << total_qty 
                  << "  (" << order_count << " orders)\n";
    }
    for (auto it = bids.rbegin(); it != bids.rend(); ++it) {
        Quantity total_qty = 0;
        int order_count = 0;
        Order* current = it->second.first;
        while (current) {
            total_qty += current->qty;
            order_count++;
            current = current->next;
        }   
        std::cout << "BID | Price: " << it->first 
                  << " | Qty: " << total_qty 
                  << "  (" << order_count << " orders)\n";
    }
}
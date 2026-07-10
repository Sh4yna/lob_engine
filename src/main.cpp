#include "engine.hpp"
#include <iostream>
#include <fstream>
#include <string>

void simulate_feed(MatchingEngine& Engine){
    Engine.process_add(1, Side::BUY,10050,100,1000000);
    Engine.process_add(2, Side::SELL, 10060, 50, 1000010);
    Engine.process_add(3, Side::SELL, 10050, 100, 1000020);
    Engine.print_book_snapshot();
}

int main(){
    LatencyRecorder recorder(1000000);
    MatchingEngine Engine(1000000,recorder);
    simulate_feed(Engine);
    for (const auto& trade : Engine.get_trades()) {
        std::cout << "Trade: " << trade.match_qty << " @ " << trade.match_price 
                  << " (Buyer: " << trade.buyer_id << ", Seller: " << trade.seller_id << ")\n";
    }
    recorder.print_stats(3.5);

}
#include <iostream>
#include <algorithm>
#include <vector>
using namespace std;


// Defining an Order using a struct
struct Order{
    string id;
    string Side;
    int Price;
    int Quantity;
};

int bestBuy(vector<Order> orders){
    int maxPrice = INT_MIN;
    string maxID = "";
    int bestOrder=-1;
    for(std::size_t i =0; i<orders.size(); i++){
        if(orders[i].Side == "Buy" && orders[i].Price > maxPrice){
            maxPrice = orders[i].Price;
            maxID = orders[i].id;
            bestOrder= i;
        }
    }

    cout << "Max Price is : " << maxPrice << " For Order ID: " <<maxID<<"\n";

    return bestOrder;
}

int bestSell(vector<Order> orders){
    int minPrice = INT_MAX;
    string minID = "";
    int bestSellOrder=-1;
    for(std::size_t i =0; i<orders.size(); i++){
        if(orders[i].Side == "Sell" && orders[i].Price < minPrice){
            minPrice = orders[i].Price;
            minID = orders[i].id;
            bestSellOrder= i;
        }
    }

    cout << "Min Price is : " << minPrice << " For Order ID: " <<minID<<"\n";

    return bestSellOrder;
}

bool cancelOrder(vector<Order>& orders, string id){
    for(std::size_t i =0;i<orders.size();i++){
        if(orders[i].id==id){
            orders.erase(orders.begin()+i);
            return true;
        }
    }
    return false;
}

bool validateOrder(const Order& incoming, const std::vector<Order>& orders) {
    if (incoming.id.empty()) {
        cout << "Rejected: empty order ID\n";
        return false;
    }

    if (incoming.Side != "Buy" && incoming.Side != "Sell") {
        cout << "Rejected " << incoming.id << ": invalid side\n";
        return false;
    }

    if (incoming.Price <= 0) {
        cout << "Rejected " << incoming.id << ": price must be positive\n";
        return false;
    }

    if (incoming.Quantity <= 0) {
        cout << "Rejected " << incoming.id << ": quantity must be positive\n";
        return false;
    }

    for (const Order& resting : orders) {
        if (resting.id == incoming.id) {
            cout << "Rejected " << incoming.id << ": duplicate ID\n";
            return false;
        }
    }

    return true;
}

int main() {
    std::vector<Order> orders = {{"S2", "Sell", 101, 2}};

    const std::vector<Order> invalidOrders = {
        {"",   "Buy",  101, 1},
        {"B1", "Hold", 101, 1},
        {"B2", "Buy",    0, 1},
        {"B3", "Buy",  101, 0},
        {"S2", "Buy",  101, 1}
    };

    for (const Order& incoming : invalidOrders) {
        if (validateOrder(incoming, orders)) {
            cout << "Test failed: invalid order was accepted\n";
            return 1;
        }

        if (orders.size() != 1 || orders.front().id != "S2" ||
            orders.front().Side != "Sell" || orders.front().Price != 101 ||
            orders.front().Quantity != 2) {
            std::cout << "Test failed: book changed after rejection\n";
            return 1;
        }
    }

    if (!cancelOrder(orders, "S2") || !orders.empty()) {
        std::cout << "Test failed: cancelling S2 should empty the book\n";
        return 1;
    }
    std::cout << "Cancelled S2\n";

    Order reused{"S2", "Sell", 101, 1};
    if (!validateOrder(reused, orders)) {
        std::cout << "Test failed: S2 should be reusable after cancellation\n";
        return 1;
    }

    // The book is empty, so there is no bid to match against.
    orders.push_back(reused);

    for (const Order& order : orders) {
        std::cout << "Final book: " << order.id << ' ' << order.Side << ' '
                  << order.Price << " x " << order.Quantity << '\n';
    }

    return 0;
}

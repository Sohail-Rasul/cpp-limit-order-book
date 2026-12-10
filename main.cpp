#include <iostream>
#include <algorithm>
#include <climits>
#include <sstream>
#include <string>
#include <vector>
using namespace std;


// Defining an Order using a struct
struct Order{
    string id;
    string Side;
    int Price;
    int Quantity;
};

// Return the index of the highest resting bid, or -1 if there is no buy.
// The vector is in arrival order. A strict > keeps the first bid at a tied price.
int bestBuy(const vector<Order>& orders){
    int maxPrice = INT_MIN;
    int bestOrder=-1;
    for(std::size_t i =0; i<orders.size(); i++){
        if(orders[i].Side == "Buy" && orders[i].Price > maxPrice){
            maxPrice = orders[i].Price;
            bestOrder= i;
        }
    }

    return bestOrder;
}

// Return the index of the lowest resting ask, or -1 if there is no sell.
// A strict < keeps the first ask at a tied price.
int bestSell(const vector<Order>& orders){
    int minPrice = INT_MAX;
    int bestSellOrder=-1;
    for(std::size_t i =0; i<orders.size(); i++){
        if(orders[i].Side == "Sell" && orders[i].Price < minPrice){
            minPrice = orders[i].Price;
            bestSellOrder= i;
        }
    }

    return bestSellOrder;
}

// Erase a resting order by ID. The & lets erase change the caller's vector.
// Return false if the entire book was searched without finding the ID.
bool cancelOrder(vector<Order>& orders, string id){
    for(std::size_t i =0;i<orders.size();i++){
        if(orders[i].id==id){
            orders.erase(orders.begin()+i);
            return true;
        }
    }
    return false;
}

// Check the submission before matching. The const references give read-only
// access to the order and book. IDs are unique across both sides of the book.
bool validateOrder(const Order& incoming, const std::vector<Order>& orders,
                   ostream& cout = std::cout) {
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

// Change the caller's book while using a local copy of incoming to track
// its remaining shares. The demo sends messages to the terminal through cout.
// Tests pass an ostringstream, which saves the same messages as text.
bool submitOrder(vector<Order>& orders, Order incoming, ostream& out) {
    if (!validateOrder(incoming, orders, out)) {
        return false;
    }
    const bool buying = incoming.Side == "Buy";
    while (incoming.Quantity > 0) {
        // Find the best order on the opposite side for this fill.
        int index = buying ? bestSell(orders) : bestBuy(orders);
        if (index == -1) {
            break;
        }
        // This reference points to the actual order in the vector.
        Order& resting = orders[index];
        // A buy has a maximum price and a sell has a minimum price.
        // If the best price is outside that limit, the rest are too.
        if ((buying && resting.Price > incoming.Price) ||
            (!buying && resting.Price < incoming.Price)) {
            break;
        }
        // The smaller remainder is what can trade at the resting price.
        int fill = std::min(incoming.Quantity, resting.Quantity);
        incoming.Quantity -= fill;
        resting.Quantity -= fill;
        out << incoming.id << (buying ? " buys " : " sells ") << fill
            << (buying ? " from " : " to ") << resting.id << " at " << resting.Price << '\n';
        if (resting.Quantity == 0) {
            // Erase invalidates the reference and can shift later indices.
            // The next iteration searches the updated vector again.
            orders.erase(orders.begin() + index);
        }
    }
    // Any unfilled shares join the end of the book at the original limit.
    if (incoming.Quantity > 0) {
        orders.push_back(incoming);
    }
    return true;  // Accepted, even if no shares traded.
}

// Build one line per resting order in arrival order. str() returns the text
// so the demo can print it and the tests can compare it to the expected book.
string describeBook(const vector<Order>& orders) {
    ostringstream out;
    for (const Order& order : orders) {
        out << order.id << ' ' << order.Side << ' ' << order.Price
            << " x " << order.Quantity << '\n';
    }
    return out.str();
}

// Run the worked examples through the same functions the demo uses.
int runTests() {
    int total = 0;
    int failed = 0;
    // This local function uses [&] to update total and failed by reference.
    auto check = [&](const string& name, bool passed) {
        ++total;
        if (!passed) {
            ++failed;
            cerr << "FAIL: " << name << '\n';
        }
    };
    // Each row defines the starting book, one submission, and its expected results.
    struct Case {
        string name;
        vector<Order> book;
        Order incoming;
        string output;
        string finalBook;
    };
    const vector<Case> cases = {
        {"Equal limits", {{"S1", "Sell", 100, 3}}, {"B1", "Buy", 100, 3},
         "B1 buys 3 from S1 at 100\n", ""},
        {"Exact sell", {{"B1", "Buy", 101, 3}}, {"S1", "Sell", 100, 3},
         "S1 sells 3 to B1 at 101\n", ""},
        {"Resting remainder", {{"B1", "Buy", 101, 5}}, {"S1", "Sell", 100, 3},
         "S1 sells 3 to B1 at 101\n", "B1 Buy 101 x 2\n"},
        {"Incoming remainder", {{"B1", "Buy", 101, 3}}, {"S1", "Sell", 100, 5},
         "S1 sells 3 to B1 at 101\n", "S1 Sell 100 x 2\n"},
        {"Noncrossing prices", {{"B1", "Buy", 99, 3}}, {"S1", "Sell", 100, 2},
         "", "B1 Buy 99 x 3\nS1 Sell 100 x 2\n"},
        {"No opposite side", {{"S1", "Sell", 99, 4}}, {"S2", "Sell", 100, 2},
         "", "S1 Sell 99 x 4\nS2 Sell 100 x 2\n"}
    };
    for (const auto& test : cases) {
        // Give each test a fresh copy and capture its messages in memory.
        auto book = test.book;
        ostringstream out;
        bool accepted = submitOrder(book, test.incoming, out);
        check(test.name, accepted && out.str() == test.output &&
              describeBook(book) == test.finalBook);
    }

    // Submit the three sells in arrival order, then check the fills and cancellations.
    vector<Order> book;
    ostringstream out;
    submitOrder(book, {"S1", "Sell", 101, 5}, out);
    submitOrder(book, {"S2", "Sell", 101, 4}, out);
    submitOrder(book, {"S3", "Sell", 100, 3}, out);
    bool accepted = submitOrder(book, {"B1", "Buy", 101, 10}, out);
    const string remainder = "S2 Sell 101 x 2\n";
    check("Price-time fill sequence", accepted &&
          out.str() == "B1 buys 3 from S3 at 100\n"
                       "B1 buys 5 from S1 at 101\n"
                       "B1 buys 2 from S2 at 101\n" &&
          describeBook(book) == remainder);
    bool cancelled = cancelOrder(book, "S9");
    check("Missing cancellation", !cancelled && describeBook(book) == remainder);
    cancelled = cancelOrder(book, "S2");
    check("Cancel remainder", cancelled && book.empty());

    // Start the rejection checks with S2 resting. The duplicate buy would
    // cross S2's price, so this also checks that validation runs before matching.
    book = {{"S2", "Sell", 101, 2}};
    struct Rejection {
        Order incoming;
        string message;
    };
    const vector<Rejection> rejections = {
        {{"", "Buy", 101, 1}, "Rejected: empty order ID"},
        {{"B1", "Hold", 101, 1}, "Rejected B1: invalid side"},
        {{"B2", "Buy", 0, 1}, "Rejected B2: price must be positive"},
        {{"B3", "Buy", 101, 0}, "Rejected B3: quantity must be positive"},
        {{"S2", "Buy", 101, 1}, "Rejected S2: duplicate ID"}
    };
    for (const auto& test : rejections) {
        ostringstream rejectionOutput;
        accepted = submitOrder(book, test.incoming, rejectionOutput);
        check(test.message, !accepted && rejectionOutput.str() == test.message + '\n' &&
              describeBook(book) == remainder);
    }
    cancelled = cancelOrder(book, "S2");
    ostringstream reuseOutput;
    accepted = submitOrder(book, {"S2", "Sell", 101, 1}, reuseOutput);
    check("Reuse cancelled ID", cancelled && accepted && reuseOutput.str().empty() &&
          describeBook(book) == "S2 Sell 101 x 1\n");
    cout << total - failed << '/' << total << " checks passed\n";
    return failed == 0 ? 0 : 1;
}

// Run the tests with --test. A normal launch runs the hard-coded demo.
int main(int argc, char* argv[]) {
    if (argc == 2 && string(argv[1]) == "--test") {
        return runTests();
    }
    vector<Order> orders;
    cout << "Limit order book demo\n";
    submitOrder(orders, {"S1", "Sell", 101, 5}, cout);
    submitOrder(orders, {"S2", "Sell", 101, 4}, cout);
    submitOrder(orders, {"S3", "Sell", 100, 3}, cout);
    cout << "\nResting sells (price in ticks x shares)\n"
         << describeBook(orders);

    cout << "\nSubmit B1 Buy 101 x 10\n";
    submitOrder(orders, {"B1", "Buy", 101, 10}, cout);
    cout << "\nBook after matching\n" << describeBook(orders);

    cout << '\n';
    for (const string id : {"S9", "S2"}) {
        if (cancelOrder(orders, id)) {
            cout << "Cancelled " << id << '\n';
        } else {
            cout << "Order " << id << " not found\n";
        }
    }
    cout << "\nFinal book\n"
         << (orders.empty() ? "Book is empty\n" : describeBook(orders));
    return 0;
}

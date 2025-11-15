#include <bits/stdc++.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <deque>
#include <atomic>

using namespace std;
using steady = chrono::steady_clock;

enum class Side
{
    BUY,
    SELL
};

struct Order
{
    long long id;
    Side side;
    double price;
    int qty;
    steady::time_point ts;
    Order(long long id_, Side s, double p, int q)
        : id(id_), side(s), price(p), qty(q), ts(steady::now()) {}
};

struct Trade
{
    long long buy_id;
    long long sell_id;
    double price;
    int qty;
    steady::time_point ts;
};

class OrderBook
{
private:
    map<double, deque<Order>, greater<double>> buys;
    map<double, deque<Order>, less<double>> sells;
    mutex mtx;
    condition_variable cv;
    atomic<bool> new_order{false};
    atomic<bool> stop_flag{false};
    vector<Trade> trades;

public:
    void add_order(const Order &o)
    {
        unique_lock<mutex> lk(mtx);
        if (o.side == Side::BUY)
        {
            buys[o.price].push_back(o);
        }
        else
        {
            sells[o.price].push_back(o);
        }
        new_order = true;
        lk.unlock();
        cv.notify_one();
    }

    void matcher_loop()
    {
        while (!stop_flag)
        {
            unique_lock<mutex> lk(mtx);
            cv.wait(lk, [&]
                    { return new_order || stop_flag; });
            if (stop_flag)
                break;
            new_order = false;

            while (true)
            {
                if (buys.empty() || sells.empty())
                    break;
                auto buy_it = buys.begin();   // highest buy price
                auto sell_it = sells.begin(); // lowest sell price
                if (buy_it->first < sell_it->first)
                    break; // no price cross

                Order buy_order = buy_it->second.front();
                Order sell_order = sell_it->second.front();

                int traded_qty = min(buy_order.qty, sell_order.qty);
                double trade_price = sell_order.ts <= buy_order.ts ? sell_order.price : buy_order.price;
                // Record trade
                trades.push_back(Trade{buy_order.id, sell_order.id, trade_price, traded_qty, steady::now()});
                cout << "[TRADE] buy_id=" << buy_order.id << " sell_id=" << sell_order.id
                     << " price=" << trade_price << " qty=" << traded_qty << '\n';

                buy_it->second.front().qty -= traded_qty;
                sell_it->second.front().qty -= traded_qty;

                if (buy_it->second.front().qty == 0)
                {
                    buy_it->second.pop_front();
                    if (buy_it->second.empty())
                        buys.erase(buy_it);
                }
                if (sell_it->second.front().qty == 0)
                {
                    sell_it->second.pop_front();
                    if (sell_it->second.empty())
                        sells.erase(sell_it);
                }
            }
        }
    }

    void stop()
    {
        stop_flag = true;
        cv.notify_all();
    }

    void print_book()
    {
        unique_lock<mutex> lk(mtx);
        cout << "=== ORDER BOOK SNAPSHOT ===\n";
        cout << "BUYS (price desc):\n";
        for (auto &p : buys)
        {
            int total = 0;
            for (auto &o : p.second)
                total += o.qty;
            cout << " price " << p.first << " total_qty " << total << '\n';
        }
        cout << "SELLS (price asc):\n";
        for (auto &p : sells)
        {
            int total = 0;
            for (auto &o : p.second)
                total += o.qty;
            cout << " price " << p.first << " total_qty " << total << '\n';
        }
    }
};

static atomic<long long> global_order_id{1};

void producer_thread(OrderBook &book, Side side, const vector<tuple<double, int, int>> &schedule, int sleep_ms_between = 200)
{

    for (auto &t : schedule)
    {
        double price;
        int qty, delay;
        tie(price, qty, delay) = t;
        this_thread::sleep_for(chrono::milliseconds(delay));
        long long id = global_order_id++;
        Order o(id, side, price, qty);
        cout << "[ORDER] id=" << id << " side=" << (side == Side::BUY ? "BUY" : "SELL")
             << " price=" << price << " qty=" << qty << '\n';
        book.add_order(o);
        if (sleep_ms_between > 0)
            this_thread::sleep_for(chrono::milliseconds(sleep_ms_between));
    }
}

int main()
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    OrderBook book;
    thread matcher(&OrderBook::matcher_loop, &book);

    vector<tuple<double, int, int>> buy_schedule = {
        {100.0, 10, 100}, {101.0, 5, 80}, {99.5, 20, 200}, {102.0, 10, 50}};
    vector<tuple<double, int, int>> sell_schedule = {
        {101.0, 7, 120}, {100.0, 8, 150}, {99.0, 15, 180}, {102.0, 10, 60}};

    thread buyer(producer_thread, ref(book), Side::BUY, buy_schedule, 120);
    thread seller(producer_thread, ref(book), Side::SELL, sell_schedule, 130);

    buyer.join();
    seller.join();

    this_thread::sleep_for(chrono::seconds(1));
    book.print_book();
    book.stop();
    matcher.join();

    cout << "Done. Trades finished.\n";
    return 0;
}

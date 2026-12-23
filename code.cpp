#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <chrono>

using namespace std;

class Coffee {
protected:
    int id;
    string name;
    int price;

public:
    Coffee(int i, string n, int p) {
        id = i;
        name = n;
        price = p;
    }

    virtual ~Coffee() {} 

   
    int getId() { return id; }
    string getName() { return name; }
    int getPrice() { return price; }

    
    virtual void prepare() {
        cout << "Պատրաստվում է սուրճ..." << endl;
    }
};


class BlackCoffee : public Coffee {
public:
    BlackCoffee(int i, string n, int p) : Coffee(i, n, p) {}

    void prepare() override {
        cout << "-> Աղում ենք հատիկները և եփում սև սուրճ..." << endl;
    }
};


class MilkCoffee : public Coffee {
public:
    MilkCoffee(int i, string n, int p) : Coffee(i, n, p) {}

    void prepare() override {
        cout << "-> Եփում ենք սուրճը և ավելացնում տաք կաթ..." << endl;
    }
};


class Order {
private:
    Coffee* coffee;
    int sugar;
    int change;

public:
    Order(Coffee* c, int s, int ch) {
        if (s < 1 || s > 5) {
            throw string("Շաքարը պետք է լինի 1-ից 5:");
        }
        coffee = c;
        sugar = s;
        change = ch;
    }

    Coffee* getCoffee() { return coffee; }
    int getSugar() { return sugar; }
    int getChange() { return change; }
};


class CoffeeMachine {
private:
    vector<Coffee*> menu;
    queue<Order> orders;
    mutex mtx;
    thread worker;
    bool isRunning;

    // 1 ծորակի ֆոնային հոսքը
    void brewLoop() {
        while (isRunning || !orders.empty()) {
            bool hasOrder = false;
            Order current(nullptr, 1, 0);

            mtx.lock();
            if (!orders.empty()) {
                current = orders.front();
                orders.pop();
                hasOrder = true;
            }
            mtx.unlock();

            if (hasOrder) {
                Coffee* c = current.getCoffee();
                cout << "\n[Ծորակ] Պատրաստվում է " << c->getName() 
                     << " (շաքար՝ " << current.getSugar() << "/5)" << endl;
                
                c->prepare(); // Պոլիմորֆ կանչ
                this_thread::sleep_for(chrono::seconds(6));

                cout << "\n----------------------------" << endl;
                cout << "ՎԵՐՑՐԵՔ ՍՈՒՐՃԸ (" << c->getName() << ")" << endl;
                if (current.getChange() > 0) {
                    cout << "Վերցրեք մանրը՝ " << current.getChange() << " դրամ" << endl;
                }
                cout << "ՇՆՈՐՀԱԿԱԼՈՒԹՅՈՒՆ:" << endl;
                cout << "----------------------------\n" << endl;
            } else {
                this_thread::sleep_for(chrono::milliseconds(150));
            }
        }
    }

public:
    
    CoffeeMachine() {
        isRunning = true;
        menu.push_back(new BlackCoffee(1, "Էսպրեսսո", 150));
        menu.push_back(new BlackCoffee(2, "Ամերիկանո", 200));
        menu.push_back(new MilkCoffee(3, "Կապուչինո", 300));
        menu.push_back(new MilkCoffee(4, "Լատտե", 350));
        menu.push_back(new MilkCoffee(5, "Մոկկա", 400));
        menu.push_back(new MilkCoffee(6, "Ֆլեթ Ուայթ", 350));
        menu.push_back(new MilkCoffee(7, "Ռաֆ Սուրճ", 450));
        menu.push_back(new MilkCoffee(8, "Տաք Շոկոլադ", 250));

        worker = thread(&CoffeeMachine::brewLoop, this);
    }

  
    ~CoffeeMachine() {
        stop();
        for (int i = 0; i < (int)menu.size(); i++) {
            delete menu[i];
        }
    }

    void stop() {
        if (isRunning) {
            isRunning = false;
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    void showMenu() {
        cout << "\n=== ՍՈՒՐՃԻ ՄԵՆՅՈՒ ===" << endl;
        for (int i = 0; i < (int)menu.size(); i++) {
            cout << menu[i]->getId() << ". " << menu[i]->getName() 
                 << " - " << menu[i]->getPrice() << " դրամ" << endl;
        }
        cout << "0. Ելք" << endl;
    }

    Coffee* selectCoffee(int id) {
        if (id < 1 || id > 8) {
            throw string("Ընտրեք 1-ից 8 համարը:");
        }
        return menu[id - 1];
    }

    void addOrder(Order ord) {
        mtx.lock();
        orders.push(ord);
        mtx.unlock();
    }
};

int main() {
    CoffeeMachine machine;

    while (true) {
        try {
            machine.showMenu();
            int choice;
            cout << "Ընտրեք համարը: ";
            cin >> choice;

            if (cin.fail()) {
                cin.clear();
                cin.ignore(1000, '\n');
                throw string("Մուտքագրեք միայն թիվ:");
            }

            if (choice == 0) break;

            Coffee* selected = machine.selectCoffee(choice);
            cout << "Ընտրված է՝ " << selected->getName() << " (" << selected->getPrice() << " դրամ)" << endl;

            int money = 0;
            while (money < selected->getPrice()) {
                int m;
                cout << "Մուտքագրեք գումար (մնաց " << selected->getPrice() - money << "): ";
                cin >> m;
                if (cin.fail() || m <= 0) {
                    cin.clear();
                    cin.ignore(1000, '\n');
                    throw string("Գումարը պետք է լինի դրական թիվ:");
                }
                money += m;
            }

            int change = money - selected->getPrice();

            int sugar;
            cout << "Շաքարի չափը (1-5): ";
            cin >> sugar;
            if (cin.fail()) {
                cin.clear();
                cin.ignore(1000, '\n');
                throw string("Շաքարի չափը պետք է լինի թիվ:");
            }

            Order ord(selected, sugar, change);
            machine.addOrder(ord);
            cout << "Պատվերն ընդունված է:" << endl;

        } catch (string errorMsg) {
            cout << "\n[ՍԽԱԼ] " << errorMsg << "\n" << endl;
        }
    }

    cout << "Ապարատն անջատվում է..." << endl;
    machine.stop();
    return 0;
}

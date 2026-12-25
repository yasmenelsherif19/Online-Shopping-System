// Online Shopping System - Data Structures project (C++17 + Qt Widgets)
// Array = products | Linked List = cart | Stack = undo | Queue = orders (all written by hand)
#include <QApplication>
#include <QMainWindow>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QScrollArea>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QStatusBar>
#include <QPainter>
#include <QDebug>

// ======================= MODELS =======================
struct Product { int id = 0; QString name; double price = 0; QString category; int stock = 0; QString image; };
struct OrderItem { int productId = 0; QString name; double price = 0; int quantity = 0; };
const int MAX_ITEMS = 10;                       // the shop has only 10 products
struct Order {
    int id = 0; QString customer, phone, address;
    OrderItem items[MAX_ITEMS]; int itemCount = 0;  // fixed array, no std::vector
    double total = 0; QString status = "Pending";
    QString summary() const {
        QString s;
        for (int i = 0; i < itemCount; i++) s += (i ? ", " : "") + QString::number(items[i].quantity) + " x " + items[i].name;
        return s;
    }
};

// =================== LINKED LIST (CART) ===================
struct CartNode { int id; QString name; double price; int qty; CartNode* next; };
class CartList {
public:
    CartNode* head = nullptr; int count = 0;
    CartList() = default;
    CartList(const CartList&) = delete;
    ~CartList() { clearCart(); }
    bool isEmpty() const { return head == nullptr; }
    CartNode* find(int id) const { for (CartNode* c = head; c; c = c->next) if (c->id == id) return c; return nullptr; }
    int quantityOf(int id) const { CartNode* n = find(id); return n ? n->qty : 0; }
    void addToCart(int id, const QString& name, double price, int qty) {
        if (CartNode* n = find(id)) { n->qty += qty; return; }          // same product -> only increase quantity
        CartNode* node = new CartNode{id, name, price, qty, nullptr};
        if (!head) head = node;
        else { CartNode* c = head; while (c->next) c = c->next; c->next = node; }  // append at the end
        count++;
    }
    bool removeFromCart(int id) {
        CartNode *cur = head, *prev = nullptr;
        while (cur && cur->id != id) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        if (prev) prev->next = cur->next; else head = cur->next;        // unlink the node
        delete cur; count--; return true;
    }
    bool updateQuantity(int id, int q) { CartNode* n = find(id); if (!n || q < 1) return false; n->qty = q; return true; }
    double calculateTotal() const { double t = 0; for (CartNode* c = head; c; c = c->next) t += c->price * c->qty; return t; }
    int totalItems() const { int t = 0; for (CartNode* c = head; c; c = c->next) t += c->qty; return t; }
    void displayCart() const { for (CartNode* c = head; c; c = c->next) qDebug() << c->name << c->qty; }
    void clearCart() { while (head) { CartNode* d = head; head = head->next; delete d; } count = 0; }
};

// ==================== STACK (UNDO, array based) ====================
enum ActionType { ACT_ADD, ACT_REMOVE, ACT_CHANGE };
struct UndoAction { ActionType type = ACT_ADD; int id = 0; QString name; double price = 0; int oldQty = 0; int newQty = 0; };
class UndoStack {
    static const int CAP = 100;
    UndoAction items[CAP]; int top = -1;
public:
    bool isEmpty() const { return top == -1; }
    bool isFull() const { return top == CAP - 1; }
    bool push(const UndoAction& a) { if (isFull()) return false; items[++top] = a; return true; }
    bool pop(UndoAction& a) { if (isEmpty()) return false; a = items[top--]; return true; }
    void clear() { top = -1; }
    // Pop the last action and restore the quantity the product had BEFORE it (0 = not in cart).
    bool undoLastAction(CartList& cart, QString& msg) {
        UndoAction a;
        if (!pop(a)) { msg = "Nothing to undo yet."; return false; }
        if (a.oldQty == 0) cart.removeFromCart(a.id);
        else if (cart.find(a.id)) cart.updateQuantity(a.id, a.oldQty);
        else cart.addToCart(a.id, a.name, a.price, a.oldQty);
        msg = a.type == ACT_ADD ? "Undid: adding " + a.name
            : a.type == ACT_REMOVE ? "Undid: removing " + a.name : "Undid: quantity change of " + a.name;
        return true;
    }
};

// ==================== QUEUE (ORDERS, linked list based) ====================
struct OrderNode { Order order; OrderNode* next; };
class OrderQueue {
public:
    OrderNode *front = nullptr, *rear = nullptr; int count = 0;
    OrderQueue() = default;
    OrderQueue(const OrderQueue&) = delete;
    ~OrderQueue() { Order o; while (dequeue(o)) {} }
    bool isEmpty() const { return front == nullptr; }
    void enqueue(const Order& o) {                                      // add at the rear
        OrderNode* n = new OrderNode{o, nullptr};
        if (rear) rear->next = n; else front = n;
        rear = n; count++;
    }
    bool dequeue(Order& o) {                                            // remove from the front
        if (!front) return false;
        OrderNode* old = front; o = old->order; front = front->next;
        if (!front) rear = nullptr;
        delete old; count--; return true;
    }
    bool processNextOrder(Order& o) { if (!dequeue(o)) return false; o.status = "Completed"; return true; }
    void displayOrders() const { for (OrderNode* n = front; n; n = n->next) qDebug() << n->order.id << n->order.customer; }
};

// ==================== SHOP MANAGER (logic, no GUI code) ====================
class ShopManager {
public:
    Product products[10] = {                                            // fixed-size ARRAY
        {1, "Headphones", 59.99, "Electronics", 15, "images/headphones.png"}, {2, "Smart Watch", 129.99, "Electronics", 8, "images/smartwatch.png"},
        {3, "Wireless Mouse", 24.99, "Electronics", 20, "images/mouse.png"}, {4, "T-Shirt", 14.99, "Clothes", 30, "images/tshirt.png"},
        {5, "Hoodie", 39.99, "Clothes", 12, "images/hoodie.png"}, {6, "Jeans", 44.99, "Clothes", 18, "images/jeans.png"},
        {7, "Backpack", 49.99, "Accessories", 10, "images/backpack.png"}, {8, "Sunglasses", 19.99, "Accessories", 25, "images/sunglasses.png"},
        {9, "Water Bottle", 12.99, "Accessories", 40, "images/bottle.png"}, {10, "Sneakers", 79.99, "Shoes", 9, "images/sneakers.png"}};
    CartList cart; UndoStack undo; OrderQueue pending, history; int nextOrderId = 1001;

    void displayProducts() const { for (const Product& p : products) qDebug() << p.id << p.name << p.price << p.stock; }
    Product* findProductById(int id) { for (Product& p : products) if (p.id == id) return &p; return nullptr; }
    // fills results[] with array indexes of matches (empty text = any name, "All" = any category)
    int searchAndFilter(const QString& text, const QString& cat, int results[]) const {
        int n = 0; QString w = text.trimmed();
        for (int i = 0; i < 10; i++)
            if ((w.isEmpty() || products[i].name.contains(w, Qt::CaseInsensitive)) && (cat == "All" || products[i].category == cat)) results[n++] = i;
        return n;
    }
    int searchProduct(const QString& text, int r[]) const { return searchAndFilter(text, "All", r); }
    int filterByCategory(const QString& cat, int r[]) const { return searchAndFilter("", cat, r); }

    void record(ActionType t, const Product& p, int oldQ, int newQ) { undo.push({t, p.id, p.name, p.price, oldQ, newQ}); }
    bool addToCart(int id, QString& msg) {
        Product* p = findProductById(id); int cur = cart.quantityOf(id);
        if (!p) { msg = "Product not found."; return false; }
        if (cur + 1 > p->stock) { msg = p->stock == 0 ? p->name + " is out of stock." : "Only " + QString::number(p->stock) + " x " + p->name + " available."; return false; }
        cart.addToCart(id, p->name, p->price, 1); record(ACT_ADD, *p, cur, cur + 1);
        msg = p->name + " added to cart."; return true;
    }
    bool removeFromCart(int id, QString& msg) {
        CartNode* n = cart.find(id); Product* p = findProductById(id);
        if (!n || !p) { msg = "This product is not in the cart."; return false; }
        int q = n->qty; cart.removeFromCart(id); record(ACT_REMOVE, *p, q, 0);
        msg = p->name + " removed from cart."; return true;
    }
    bool changeQuantity(int id, int change, QString& msg) {
        CartNode* n = cart.find(id); Product* p = findProductById(id);
        if (!n || !p) { msg = "This product is not in the cart."; return false; }
        int oldQ = n->qty, newQ = oldQ + change;
        if (newQ < 1) { msg = "Minimum quantity is 1. Use Remove to delete the product."; return false; }
        if (newQ > p->stock) { msg = "Only " + QString::number(p->stock) + " x " + p->name + " available."; return false; }
        cart.updateQuantity(id, newQ); record(ACT_CHANGE, *p, oldQ, newQ);
        msg = p->name + " quantity: " + QString::number(newQ); return true;
    }
    bool undoLastAction(QString& msg) { return undo.undoLastAction(cart, msg); }

    bool checkout(const QString& name, const QString& phone, const QString& address, QString& msg) {
        if (cart.head == nullptr) { msg = "Your cart is empty."; return false; }
        if (name.trimmed().isEmpty() || phone.trimmed().isEmpty() || address.trimmed().isEmpty()) { msg = "Please fill in name, phone and address."; return false; }
        int digits = 0;
        for (QChar c : phone) { if (c.isDigit()) digits++; else if (c != '+' && c != ' ' && c != '-') digits = -99; }
        if (digits < 7) { msg = "Please enter a valid phone number (digits, +, -, spaces; at least 7 digits)."; return false; }
        for (CartNode* n = cart.head; n; n = n->next) {                 // verify stock BEFORE changing anything
            Product* p = findProductById(n->id);
            if (!p || n->qty < 1 || n->qty > p->stock) { msg = "Not enough stock for " + n->name + "."; return false; }
        }
        Order o; o.id = nextOrderId++; o.customer = name.trimmed(); o.phone = phone.trimmed(); o.address = address.trimmed();
        o.total = cart.calculateTotal();
        for (CartNode* n = cart.head; n && o.itemCount < MAX_ITEMS; n = n->next) o.items[o.itemCount++] = {n->id, n->name, n->price, n->qty};
        for (CartNode* n = cart.head; n; n = n->next) findProductById(n->id)->stock -= n->qty;   // stock decreases only now
        pending.enqueue(o); cart.clearCart(); undo.clear();
        msg = "Order #" + QString::number(o.id) + " was placed successfully!"; return true;
    }
    bool processNextOrder(QString& msg) {
        Order o;
        if (!pending.processNextOrder(o)) { msg = "There are no pending orders."; return false; }
        history.enqueue(o);                                             // completed orders are kept
        msg = "Order #" + QString::number(o.id) + " (" + o.customer + ") is completed."; return true;
    }
};

// ======================= GUI (Qt Widgets) =======================
static QString money(double v) { return "$" + QString::number(v, 'f', 2); }
static const char* STYLE = R"(
QMainWindow, QWidget#page { background: #FFF8FA; }
QWidget { color: #333333; font-family: "Segoe UI"; font-size: 14px; }
QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; border: none; }
QFrame#sidebar { background: #F4A6C1; }
QFrame#sidebar QPushButton { background: transparent; color: white; text-align: left; padding: 12px 16px; border-radius: 12px; font-size: 15px; font-weight: 600; }
QFrame#sidebar QPushButton:hover { background: rgba(255,255,255,0.28); }
QFrame#sidebar QPushButton:checked { background: white; color: #D96A93; }
QLabel#appTitle { color: white; font-size: 20px; font-weight: bold; } QLabel#sideNote { color: white; font-size: 11px; }
QLabel#pageTitle { color: #C2557C; font-size: 28px; font-weight: bold; } QLabel#subtitle { color: #7A5A66; font-size: 15px; }
QLabel#sectionTitle { color: #C2557C; font-size: 18px; font-weight: bold; } QLabel#totalLabel { color: #D96A93; font-size: 22px; font-weight: bold; }
QFrame#card { background: white; border: 1px solid #F8D3E0; border-radius: 16px; } QFrame#card QLabel { background: transparent; border: none; }
QLabel#productName { font-size: 16px; font-weight: bold; } QLabel#priceLabel { color: #D96A93; font-size: 18px; font-weight: bold; }
QLabel#categoryTag { background: #FCE4EC; color: #C2557C; border-radius: 9px; padding: 2px 10px; font-size: 12px; }
QLabel#stockLabel, QLabel#statCaption { color: #7A5A66; font-size: 12px; } QLabel#statValue { color: #D96A93; font-size: 34px; font-weight: bold; }
QPushButton { background: #E88EAE; color: white; border: none; border-radius: 10px; padding: 9px 18px; font-weight: 600; }
QPushButton:hover { background: #DC7799; } QPushButton:disabled { background: #EBCAD6; }
QPushButton#secondaryBtn { background: #FCE4EC; color: #C2557C; } QPushButton#smallBtn { padding: 4px 10px; border-radius: 8px; }
QLineEdit, QComboBox, QTextEdit { background: white; border: 1px solid #F4A6C1; border-radius: 10px; padding: 7px 10px; }
QComboBox::drop-down { border: none; width: 26px; } QComboBox QAbstractItemView { background: white; selection-background-color: #FCE4EC; selection-color: #333; }
QTableWidget { background: white; border: 1px solid #F8D3E0; border-radius: 12px; alternate-background-color: #FFF3F7; }
QHeaderView::section { background: #FCE4EC; color: #C2557C; padding: 8px; border: none; font-weight: bold; }
QScrollBar:vertical { background: transparent; width: 10px; } QScrollBar::handle:vertical { background: #F4A6C1; border-radius: 5px; min-height: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; } QStatusBar { background: #FCE4EC; color: #C2557C; }
)";

static QLabel* label(const QString& t, const char* name = nullptr, Qt::Alignment a = Qt::AlignLeft) {
    QLabel* l = new QLabel(t); if (name) l->setObjectName(name); l->setAlignment(a); return l;
}
static QPushButton* button(const QString& t, const char* name = nullptr) {
    QPushButton* b = new QPushButton(t); if (name) b->setObjectName(name); b->setCursor(Qt::PointingHandCursor); return b;
}
static QFrame* card() { QFrame* f = new QFrame; f->setObjectName("card"); return f; }
static QWidget* newPage(QVBoxLayout*& lay, const QString& title) {      // empty page with a title
    QWidget* p = new QWidget; p->setObjectName("page"); p->setAttribute(Qt::WA_StyledBackground, true);
    lay = new QVBoxLayout(p); lay->setContentsMargins(28, 24, 28, 24); lay->setSpacing(12);
    lay->addWidget(label(title, "pageTitle")); return p;
}
static QTableWidget* makeTable(const QStringList& headers, int stretchColumn) {
    QTableWidget* t = new QTableWidget(0, headers.size()); t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers); t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setAlternatingRowColors(true); t->setShowGrid(false); t->verticalHeader()->setVisible(false);
    for (int c = 0; c < headers.size(); c++)
        t->horizontalHeader()->setSectionResizeMode(c, c == stretchColumn ? QHeaderView::Stretch : QHeaderView::ResizeToContents);
    return t;
}
static void cell(QTableWidget* t, int r, int c, const QString& s, Qt::Alignment a = Qt::AlignLeft | Qt::AlignVCenter) {
    QTableWidgetItem* it = new QTableWidgetItem(s); it->setTextAlignment(a); t->setItem(r, c, it);
}
static QPixmap productPixmap(const Product& p) {                        // real image if it exists, else a pink emoji
    QPixmap img(QCoreApplication::applicationDirPath() + "/" + p.image);
    if (!img.isNull()) return img.scaled(140, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    static const char* emoji[] = {"🎁", "🎧", "⌚", "🖱️", "👕", "🧥", "👖", "🎒", "🕶️", "🧴", "👟"};
    QPixmap ph(140, 140); ph.fill(Qt::transparent);
    QPainter g(&ph); g.setRenderHint(QPainter::Antialiasing); g.setPen(Qt::NoPen); g.setBrush(QColor("#FCE4EC"));
    g.drawRoundedRect(0, 0, 140, 140, 20, 20); g.setFont(QFont("Segoe UI Emoji", 42));
    g.drawText(ph.rect(), Qt::AlignCenter, QString::fromUtf8(emoji[(p.id >= 1 && p.id <= 10) ? p.id : 0])); g.end();
    return ph;
}

class MainWindow : public QMainWindow {
    ShopManager shop;                       // owns all four data structures
    QStackedWidget* pages; QPushButton* nav[6]; QLabel* stat[4];
    QLineEdit *search, *nameEdit, *phoneEdit, *addressEdit; QComboBox* category; QGridLayout* grid;
    QTableWidget *cartTable, *pendingTable, *historyTable; QLabel *cartTotal, *checkoutTotal; QTextEdit* summaryBox;

    // Shows the result of a ShopManager call, then redraws everything from the data structures.
    void report(bool ok, const QString& msg, const QString& title, bool info = false) {
        if (ok) statusBar()->showMessage("✔ " + msg, 3500);
        else if (info) QMessageBox::information(this, title, msg);
        else QMessageBox::warning(this, title, msg);
        refreshAll();
    }
    void clearForm() { nameEdit->clear(); phoneEdit->clear(); addressEdit->clear(); }

public:
    MainWindow() {
        setWindowTitle("Online Shopping System"); resize(1200, 780); setMinimumSize(1050, 680); setStyleSheet(STYLE);
        QWidget* central = new QWidget; auto* root = new QHBoxLayout(central); root->setContentsMargins(0, 0, 0, 0); root->setSpacing(0);
        QFrame* side = new QFrame; side->setObjectName("sidebar"); side->setFixedWidth(220);
        auto* sl = new QVBoxLayout(side); sl->setContentsMargins(14, 26, 14, 20); sl->setSpacing(8);
        sl->addWidget(label("🛍️ Online\nShopping System", "appTitle")); sl->addSpacing(22);
        const char* names[6] = {"🏠  Home", "🌸  Products", "🛒  Cart", "💳  Checkout", "📦  Orders", "ℹ️  About"};
        for (int i = 0; i < 6; i++) {
            nav[i] = button(names[i]); nav[i]->setCheckable(true);
            connect(nav[i], &QPushButton::clicked, this, [this, i] { showPage(i); }); sl->addWidget(nav[i]);
        }
        sl->addStretch(); sl->addWidget(label("Array • Linked List • Stack • Queue", "sideNote"));
        root->addWidget(side);
        pages = new QStackedWidget;
        for (QWidget* p : {homePage(), productsPage(), cartPage(), checkoutPage(), ordersPage(), aboutPage()}) pages->addWidget(p);
        root->addWidget(pages, 1); setCentralWidget(central); showPage(0);
    }

    // ---------- pages ----------
    QWidget* homePage() {
        QVBoxLayout* l; QWidget* p = newPage(l, "Welcome to the Online Shopping System 🌸");
        l->addWidget(label("Browse products, fill your cart and place orders.\nBuilt with Array, Linked List, Stack and Queue.", "subtitle"));
        auto* row = new QHBoxLayout; const char* caps[4] = {"Total products", "Items in your cart", "Pending orders", "Completed orders"};
        for (int i = 0; i < 4; i++) {
            QFrame* c = card(); auto* v = new QVBoxLayout(c); v->setContentsMargins(20, 18, 20, 18);
            stat[i] = label("0", "statValue"); v->addWidget(stat[i]); v->addWidget(label(caps[i], "statCaption")); row->addWidget(c);
        }
        l->addSpacing(10); l->addLayout(row); l->addSpacing(10);
        QPushButton* b = button("Browse Products  →"); b->setFixedWidth(220);
        connect(b, &QPushButton::clicked, this, [this] { showPage(1); }); l->addWidget(b); l->addStretch(); return p;
    }
    QWidget* productsPage() {
        QVBoxLayout* l; QWidget* p = newPage(l, "Products");
        auto* bar = new QHBoxLayout;
        search = new QLineEdit; search->setPlaceholderText("🔍  Search products by name..."); search->setClearButtonEnabled(true);
        category = new QComboBox; category->addItems({"All", "Electronics", "Clothes", "Accessories", "Shoes"}); category->setMinimumWidth(160);
        QPushButton* clear = button("Clear", "secondaryBtn");
        bar->addWidget(search, 1); bar->addWidget(category); bar->addWidget(clear); l->addLayout(bar);
        QScrollArea* scroll = new QScrollArea; scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
        QWidget* holder = new QWidget; grid = new QGridLayout(holder); grid->setSpacing(18); grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        scroll->setWidget(holder); l->addWidget(scroll, 1);
        connect(search, &QLineEdit::textChanged, this, [this] { refreshProducts(); });
        connect(category, &QComboBox::currentIndexChanged, this, [this] { refreshProducts(); });
        connect(clear, &QPushButton::clicked, this, [this] { search->clear(); category->setCurrentIndex(0); });
        return p;
    }
    QWidget* cartPage() {
        QVBoxLayout* l; QWidget* p = newPage(l, "Shopping Cart 🛒");
        cartTable = makeTable({"Product", "Price", "Quantity", "Subtotal", "Actions"}, 0); l->addWidget(cartTable, 1);
        cartTotal = label("Total: $0.00", "totalLabel", Qt::AlignRight); l->addWidget(cartTotal);
        auto* row = new QHBoxLayout; QPushButton* undo = button("↩  Undo Last Action", "secondaryBtn");
        QPushButton* cont = button("Continue Shopping", "secondaryBtn"); QPushButton* pay = button("Checkout  →");
        row->addWidget(undo); row->addStretch(); row->addWidget(cont); row->addWidget(pay); l->addLayout(row);
        connect(undo, &QPushButton::clicked, this, [this] { QString m; bool ok = shop.undoLastAction(m); report(ok, m, "Undo", true); });
        connect(cont, &QPushButton::clicked, this, [this] { showPage(1); });
        connect(pay, &QPushButton::clicked, this, [this] {
            if (shop.cart.isEmpty()) QMessageBox::information(this, "Checkout", "Your cart is empty. Add some products first."); else showPage(3);
        });
        return p;
    }
    QWidget* checkoutPage() {
        QVBoxLayout* l; QWidget* p = newPage(l, "Checkout 💳");
        auto* cols = new QHBoxLayout; cols->setSpacing(24);
        QFrame* form = card(); auto* fl = new QVBoxLayout(form); fl->setContentsMargins(20, 18, 20, 18);
        nameEdit = new QLineEdit; nameEdit->setPlaceholderText("Customer name");
        phoneEdit = new QLineEdit; phoneEdit->setPlaceholderText("Phone number");
        addressEdit = new QLineEdit; addressEdit->setPlaceholderText("Delivery address");
        fl->addWidget(label("Customer information", "sectionTitle"));
        fl->addWidget(label("Customer Name *")); fl->addWidget(nameEdit); fl->addWidget(label("Phone Number *")); fl->addWidget(phoneEdit);
        fl->addWidget(label("Delivery Address *")); fl->addWidget(addressEdit); fl->addStretch();
        QFrame* sum = card(); auto* sl = new QVBoxLayout(sum); sl->setContentsMargins(20, 18, 20, 18);
        summaryBox = new QTextEdit; summaryBox->setReadOnly(true); checkoutTotal = label("Total: $0.00", "totalLabel");
        sl->addWidget(label("Order summary", "sectionTitle")); sl->addWidget(summaryBox, 1); sl->addWidget(checkoutTotal);
        cols->addWidget(form, 1); cols->addWidget(sum, 1); l->addLayout(cols, 1);
        auto* row = new QHBoxLayout; QPushButton* cancel = button("Cancel", "secondaryBtn"); QPushButton* ok = button("✔  Confirm Order");
        row->addStretch(); row->addWidget(cancel); row->addWidget(ok); l->addLayout(row);
        connect(cancel, &QPushButton::clicked, this, [this] { clearForm(); showPage(2); });
        connect(ok, &QPushButton::clicked, this, [this] {
            QString m;
            if (!shop.checkout(nameEdit->text(), phoneEdit->text(), addressEdit->text(), m)) { report(false, m, "Cannot place order"); return; }
            clearForm(); QMessageBox::information(this, "Success", m); showPage(4);
        });
        return p;
    }
    QWidget* ordersPage() {
        QVBoxLayout* l; QWidget* p = newPage(l, "Orders 📦");
        auto* head = new QHBoxLayout; QPushButton* process = button("▶  Process Next Order");
        head->addWidget(label("Pending Orders (Queue - oldest first)", "sectionTitle")); head->addStretch(); head->addWidget(process); l->addLayout(head);
        pendingTable = makeTable({"Order ID", "Customer", "Items", "Total", "Status"}, 2); l->addWidget(pendingTable, 1);
        l->addWidget(label("Order History (completed)", "sectionTitle"));
        historyTable = makeTable({"Order ID", "Customer", "Phone", "Address", "Items", "Total", "Status"}, 4); l->addWidget(historyTable, 1);
        connect(process, &QPushButton::clicked, this, [this] { QString m; bool ok = shop.processNextOrder(m); report(ok, m, "Orders", true); });
        return p;
    }
    QWidget* aboutPage() {
        QVBoxLayout* l; QWidget* p = newPage(l, "About ℹ️");
        QFrame* c = card(); auto* v = new QVBoxLayout(c); v->setContentsMargins(24, 20, 24, 20); v->setSpacing(10);
        v->addWidget(label("Online Shopping System", "sectionTitle"));
        v->addWidget(label("A desktop shopping app for a Data Structures course: browse 10 products, fill a cart, undo actions,\nplace orders, and process them in the order they arrived."));
        v->addWidget(label("<b>Technologies:</b> C++17, Qt Widgets, CMake<br><b>Data structures (manual):</b> Array (products), Linked List (cart),<br>Stack (undo), Queue (orders)"));
        v->addWidget(label("<b>Team members:</b><br>• Member 1 – Name Here<br>• Member 2 – Name Here<br>• Member 3 – Name Here<br>• Member 4 – Name Here"));
        l->addWidget(c); l->addStretch(); return p;
    }

    // ---------- showing data ----------
    void showPage(int i) { refreshAll(); pages->setCurrentIndex(i); for (int k = 0; k < 6; k++) nav[k]->setChecked(k == i); }
    void refreshAll() {
        stat[0]->setText("10"); stat[1]->setText(QString::number(shop.cart.totalItems()));
        stat[2]->setText(QString::number(shop.pending.count)); stat[3]->setText(QString::number(shop.history.count));
        nav[2]->setText(QString("🛒  Cart (%1)").arg(shop.cart.totalItems()));
        refreshProducts(); refreshCart(); refreshOrders();
        QString text = shop.cart.isEmpty() ? "Your cart is empty. Please add some products first." : "";
        for (CartNode* n = shop.cart.head; n; n = n->next) text += QString::number(n->qty) + " x " + n->name + "   —   " + money(n->price * n->qty) + "\n";
        summaryBox->setPlainText(text); checkoutTotal->setText("Total: " + money(shop.cart.calculateTotal()));
    }
    void refreshProducts() {                // asks the ARRAY for matches and builds one card per product
        while (QLayoutItem* it = grid->takeAt(0)) { if (it->widget()) { it->widget()->hide(); it->widget()->deleteLater(); } delete it; }
        int found[10]; int n = shop.searchAndFilter(search->text(), category->currentText(), found);
        if (n == 0) grid->addWidget(label("No products match your search.", "subtitle"), 0, 0);
        for (int i = 0; i < n; i++) {
            const Product& p = shop.products[found[i]];
            QFrame* c = card(); c->setFixedSize(230, 345); auto* v = new QVBoxLayout(c); v->setContentsMargins(14, 14, 14, 14); v->setSpacing(7);
            QLabel* img = new QLabel; img->setPixmap(productPixmap(p)); img->setAlignment(Qt::AlignCenter);
            v->addWidget(img); v->addWidget(label(p.name, "productName", Qt::AlignCenter)); v->addWidget(label(p.category, "categoryTag"), 0, Qt::AlignHCenter);
            v->addWidget(label(money(p.price), "priceLabel", Qt::AlignCenter));
            v->addWidget(label(p.stock > 0 ? "In stock: " + QString::number(p.stock) : "Out of stock", "stockLabel", Qt::AlignCenter)); v->addStretch();
            QPushButton* add = button("🛒  Add to Cart"); add->setEnabled(p.stock > 0); int id = p.id;
            connect(add, &QPushButton::clicked, this, [this, id] { QString m; bool ok = shop.addToCart(id, m); report(ok, m, "Cannot add to cart"); });
            v->addWidget(add); grid->addWidget(c, i / 3, i % 3);
        }
    }
    void refreshCart() {                    // walks the LINKED LIST: one table row per node
        cartTable->setRowCount(0); int r = 0;
        for (CartNode* n = shop.cart.head; n; n = n->next, r++) {
            cartTable->insertRow(r); cell(cartTable, r, 0, n->name); cell(cartTable, r, 1, money(n->price));
            cell(cartTable, r, 2, QString::number(n->qty), Qt::AlignCenter); cell(cartTable, r, 3, money(n->price * n->qty));
            QWidget* w = new QWidget; auto* h = new QHBoxLayout(w); h->setContentsMargins(4, 4, 4, 4); h->setSpacing(6);
            QPushButton *minus = button("−", "smallBtn"), *plus = button("+", "smallBtn"), *del = button("🗑 Remove", "smallBtn");
            minus->setFixedWidth(34); plus->setFixedWidth(34); h->addWidget(minus); h->addWidget(plus); h->addWidget(del);
            int id = n->id;
            connect(minus, &QPushButton::clicked, this, [this, id] { QString m; bool ok = shop.changeQuantity(id, -1, m); report(ok, m, "Quantity"); });
            connect(plus, &QPushButton::clicked, this, [this, id] { QString m; bool ok = shop.changeQuantity(id, +1, m); report(ok, m, "Quantity"); });
            connect(del, &QPushButton::clicked, this, [this, id] { QString m; bool ok = shop.removeFromCart(id, m); report(ok, m, "Remove"); });
            cartTable->setCellWidget(r, 4, w); cartTable->setRowHeight(r, 50);
        }
        cartTotal->setText("Total: " + money(shop.cart.calculateTotal()));
    }
    void refreshOrders() {                  // walks the pending QUEUE and the history queue
        pendingTable->setRowCount(0); historyTable->setRowCount(0); int r = 0;
        for (OrderNode* n = shop.pending.front; n; n = n->next, r++) {
            const Order& o = n->order; pendingTable->insertRow(r);
            cell(pendingTable, r, 0, "#" + QString::number(o.id)); cell(pendingTable, r, 1, o.customer); cell(pendingTable, r, 2, o.summary());
            cell(pendingTable, r, 3, money(o.total)); cell(pendingTable, r, 4, o.status);
        }
        r = 0;
        for (OrderNode* n = shop.history.front; n; n = n->next, r++) {
            const Order& o = n->order; historyTable->insertRow(r);
            cell(historyTable, r, 0, "#" + QString::number(o.id)); cell(historyTable, r, 1, o.customer); cell(historyTable, r, 2, o.phone);
            cell(historyTable, r, 3, o.address); cell(historyTable, r, 4, o.summary()); cell(historyTable, r, 5, money(o.total)); cell(historyTable, r, 6, o.status);
        }
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    MainWindow window; window.show();
    return app.exec();
}

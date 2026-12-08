#ifndef STORE_H
#define STORE_H
#define MAX_ID_LEN 16
#define MAX_NAME_LEN 32
#define MAX_PER_LINE 256
#define MAX_BAT_QUAN 1001
#define MAX_BAT_ID 1000001

typedef struct Batch {
    int batch_qty;
    int batch_id;
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char product[MAX_ID_LEN];
    char product_na[MAX_NAME_LEN];
    int selling_pri;
    Batch *batch_head;
    Batch *batch_tail;
    struct Product *next;
} Product;

typedef struct Promo {
    char prod_a[MAX_ID_LEN];
    char prod_b[MAX_ID_LEN];
    int active;
    int N, P;
} Promo;

typedef struct CartItem {
    char pid[MAX_ID_LEN];
    int qty;
} CartItem;

typedef struct Cart{
    char cart_ID[MAX_ID_LEN];
    int cart_item;
    CartItem items[100];
    int item_count;
    int active;
} Cart;

typedef struct Store {
    Product *prod_head;
    int next_batch_id;
    Promo promo;
    Cart carts[15];
    int revenue;
    int cogs;
    int gift_cost;
} Store;

void store_init(Store *store);
void store_free_all(Store *store);
void cmd_price(Store *store, const char *pid, int price);
void cmd_query(const Store *store, const char *pid);
void cmd_import(Store *store, const char *filename);
void cmd_report(const Store *store);
void cmd_save(const Store *store, const char *filename);
void cmd_load(Store *store, const char *filename);
void cmd_cart(Store *store, const char *cid);
void cmd_add(Store *store, const char *cid, const char *pid, int qty);
void cmd_checkout(Store *store, const char *cid);
void cmd_promo(Store *store, const char *prod_a, int n, const char *prod_b, int p);

#endif
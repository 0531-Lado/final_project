#include "store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void store_init(Store *store){
    if(store == NULL)
        return;
    memset(store, 0, sizeof(Store));
    store->prod_head = NULL;
    store->next_batch_id = 1;
}

void store_free_all(Store *store){
    if(store == NULL)
        return;
    Product *p = store->prod_head;
        while(p != NULL){
            Batch *b = p->batch_head;
            while(b != NULL){
                Batch *next_b = b->next;
                free(b);
                b = next_b;
            }
            Product *next_p = p->next;
            free(p);
            p = next_p;
        }
    store->prod_head = NULL;
}

static Product *find_product(const Store *store, const char *pid){
    Product *curr = store->prod_head;
    while(curr != NULL){
        if(strcmp(curr->product, pid) == 0){
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

static Product *get_or_create_product(Store *store, const char *pid, const char *name){
    Product *prev = NULL;
    Product *curr = store->prod_head;
    while(curr != NULL){
        int cmp = strcmp(curr->product, pid);
        if(cmp == 0){
            return curr;
        }else if(cmp > 0){
            break;
        }
        prev = curr;
        curr = curr->next;
    }
    Product *new_product = malloc(sizeof(Product));
    new_product->batch_head = NULL;
    new_product->batch_tail = NULL; 
    new_product->selling_pri = -1;
    strncpy(new_product->product, pid, MAX_ID_LEN);
    new_product->product[MAX_ID_LEN - 1] = '\0';
    strncpy(new_product->product_na, name, MAX_NAME_LEN);
    new_product->product_na[MAX_NAME_LEN - 1] = '\0';
    if(prev == NULL){
        Product *temp = store->prod_head;
        store->prod_head = new_product;
        new_product->next = temp;
    }else{
        new_product->next = curr;
        prev->next = new_product;
    }
    return new_product;
}

static void read_exact_line(FILE *fp, char *buf, int size){
    if(fgets(buf, size, fp) != NULL){
        buf[strcspn(buf, "\r\n")] = '\0';
    }
}

static Cart *find_cart(Store *store, const char *cid){
    for(int i = 0; i < 15; i++){
        if(store->carts[i].active == 1 && strcmp(store->carts[i].cart_ID, cid) == 0){
            return &store->carts[i];
        }
    }
    return NULL;
}

void cmd_import(Store *store, const char *filename){
    FILE *fp = fopen(filename, "r");
    if(fp == NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    char line[MAX_PER_LINE];
    int imported_count = 0;
    while(fgets(line, sizeof(line), fp) != NULL){
        char *p1 = strstr(line, "###");
        char *p2 = strstr(line, "@@@");
        char *p3 = strstr(line, "&&&");
        line[strcspn(line, "\r\n")] = '\0';
        if(!p1 || !p2 || !p3)
            continue;
        *p1 = '\0';
        *p2 = '\0';
        *p3 = '\0';
        Product *new_product = get_or_create_product(store, line, p1 + 3);
        Batch *new_batch = malloc(sizeof(Batch));
        new_batch->batch_qty = atoi(p2 + 3);
        new_batch->unit_cost = atoi(p3 + 3);
        new_batch->batch_id = store->next_batch_id++;
        new_batch->next = NULL;
        if(new_product->batch_tail == NULL){
            new_product->batch_head = new_batch;
        }else{
            new_product->batch_tail->next = new_batch;
        }
        new_product->batch_tail = new_batch;
        imported_count++;
    }
    fclose(fp);
    printf("OK IMPORT %d\n", imported_count);
}

void cmd_price(Store *store, const char *pid, int price){
    Product *s = find_product(store, pid);
    if(s == NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }else{
        if(price < 0){
            printf("ERR INVALID_PRICE\n");
            return;
        }else{
            s->selling_pri = price;
            printf("OK PRICE %s %d\n", pid, s->selling_pri);
        }
    }
}

void cmd_query(const Store *store, const char *pid){
    Product *s = find_product(store, pid);
    if(s == NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }else{
        int total_stock = 0;
        for(Batch *p = s->batch_head; p != NULL; p = p->next){
           total_stock += p->batch_qty;
        }
        if(s->selling_pri == -1){
            printf("QUERY %s %s price=none stock=%d\n", s->product, s->product_na, total_stock);
        }else{
            printf("QUERY %s %s price=%d stock=%d\n", s->product, s->product_na, s->selling_pri, total_stock);
        }
        if(s->batch_head == NULL){
        }else{
            for(Batch *p = s->batch_head; p != NULL; p = p->next){
                printf("  #%d qty=%d cost=%d\n", p->batch_id, p->batch_qty, p->unit_cost);
            }
        }
    }
}

void cmd_report(const Store *store){
    printf("REPORT\n");
    for(Product *p = store->prod_head; p != NULL; p = p->next){
        int total_stock = 0;
        int total_value = 0;
        for(Batch *b = p->batch_head; b != NULL; b = b->next){
            total_stock += b->batch_qty;
            total_value += b->batch_qty * b->unit_cost;
        }
        if(total_stock > 0)
            printf("  %s stock=%d value=%d\n", p->product, total_stock, total_value);
    }
    printf("REVENUE %d\n", store->revenue);
    printf("COGS %d\n", store->cogs);
    printf("GIFTCOST %d\n", store->gift_cost);
    printf("PROFIT %d\n", store->revenue - store->cogs - store->gift_cost);
}

void cmd_save(const Store *store, const char *filename){
    FILE *fp = fopen(filename, "w");
    if(fp == NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    
    fprintf(fp, "NEXT_BATCH %d\n", store->next_batch_id);
    
    int prd_count = 0;
    for(Product *p = store->prod_head; p != NULL; p = p->next){
        prd_count ++;
    }
    fprintf(fp, "PRODUCTS %d\n", prd_count);
    for(Product *p = store->prod_head; p != NULL; p = p->next){
        fprintf(fp, "%s %d\n", p->product, p->selling_pri);
        fprintf(fp, "%s\n", p->product_na);
    }
    
    fprintf(fp, "PROMO %d\n", store->promo.active);
    if(store->promo.active == 1){
         fprintf(fp, "%s %d %s %d\n", store->promo.prod_a, store->promo.N, store->promo.prod_b, store->promo.P);
    }
    fprintf(fp, "TOTALS %d %d %d\n", store->revenue, store->cogs, store->gift_cost);
    
    int total_batches = 0;
    for(Product *p = store->prod_head; p != NULL; p = p->next){
        for(Batch *b = p->batch_head; b != NULL; b = b->next){
            if(b->batch_qty > 0)
                total_batches ++;
        }
    }
    fprintf(fp, "BATCHES %d\n", total_batches);
    for(Product *p = store->prod_head; p != NULL; p = p->next){
        for(Batch *b = p->batch_head; b != NULL; b = b->next){
            if(b->batch_qty > 0){
                fprintf(fp, "%s %d %d %d\n", p->product, b->batch_id, b->batch_qty, b->unit_cost);
            }
        }
    }
     
    fclose(fp);
    printf("OK SAVE\n");
}

void cmd_load(Store *store, const char *filename){
    FILE *fp = fopen(filename, "r");
    if(fp == NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    store_free_all(store);
    store_init(store);
    char line[MAX_PER_LINE];
    read_exact_line(fp, line, sizeof(line));
    sscanf(line, "NEXT_BATCH %d", &store->next_batch_id);

    int prod_count = 0;
    read_exact_line(fp, line, sizeof(line));
    sscanf(line, "PRODUCTS %d", &prod_count);
    for(int i = 0; i < prod_count; i++){
        char pid[MAX_ID_LEN];
        int price = -1;
        read_exact_line(fp, line, sizeof(line));
        sscanf(line, "%15s %d", pid, &price);
        char name[MAX_NAME_LEN] = "";
        read_exact_line(fp, line, sizeof(line));
        strncpy(name, line, MAX_NAME_LEN - 1);
        name[MAX_NAME_LEN - 1] = '\0';
        Product *p = get_or_create_product(store, pid, name);
        p->selling_pri = price;
    }

    int promo_count = 0;
    read_exact_line(fp, line, sizeof(line));
    sscanf(line, "PROMO %d", &promo_count);
    if(promo_count == 1){
        read_exact_line(fp, line, sizeof(line));
        store->promo.active = 1;
        sscanf(line, "%15s %d %15s %d", store->promo.prod_a, &store->promo.N, store->promo.prod_b, &store->promo.P);
    }

    read_exact_line(fp, line, sizeof(line));
    sscanf(line, "TOTALS %d %d %d", &store->revenue, &store->cogs, &store->gift_cost);

    int batch_count = 0;
    read_exact_line(fp, line, sizeof(line));
    sscanf(line, "BATCHES %d", &batch_count);
    for(int i = 0; i < batch_count; i++){
        char pid[MAX_ID_LEN];
        int bid, qty, cost;
        read_exact_line(fp, line, sizeof(line));
        sscanf(line, "%15s %d %d %d", pid, &bid, &qty, &cost);
        Product *p = find_product(store, pid);
        Batch *b = malloc(sizeof(Batch));
        b->batch_id = bid;
        b->batch_qty = qty;
        b->unit_cost = cost;
        b->next = NULL;
        if(p->batch_tail == NULL){
            p->batch_head = b;
        }else{
            p->batch_tail->next = b;
        }
        p->batch_tail = b;
    }
    fclose(fp);
    printf("OK LOAD\n");
}

void cmd_cart(Store *store, const char *cid){
    for(int i = 0; i < 15; i++){
        if(store->carts[i].active == 0){
            store->carts[i].active = 1;
            store->carts[i].item_count = 0;
            strncpy(store->carts[i].cart_ID, cid, MAX_ID_LEN - 1);
            store->carts[i].cart_ID[MAX_ID_LEN - 1] = '\0';
            break;
        }
    }
    printf("OK CART %s\n", cid);
    return;
}

void cmd_add(Store *store, const char *cid, const char *pid, int qty){
    Cart *c = find_cart(store, cid);
    if(c == NULL){
        printf("ERR NO_CART\n");
        return;
    }
    Product *p = find_product(store, pid);
    if(p == NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    for(int i = 0; i < c->item_count; i++){
        if(strcmp(c->items[i].pid, pid) == 0){
            c->items[i].qty += qty;
            printf("OK ADD %s %s %d\n", c->cart_ID, c->items[i].pid, c->items[i].qty);
            return;
        }
    }
    strncpy(c->items[c->item_count].pid, pid, MAX_ID_LEN - 1);
    c->items[c->item_count].pid[MAX_ID_LEN - 1] = '\0';
    c->items[c->item_count].qty = qty;
    printf("OK ADD %s %s %d\n",c->cart_ID ,c->items[c->item_count].pid, c->items[c->item_count].qty);
    c->item_count++;
}

void cmd_checkout(Store *store, const char *cid){
    Cart *c = find_cart(store, cid);
    if(c == NULL){
        printf("ERR NO_CART\n");
        return;
    }
    c->active = 0;

    for(int i = 0; i < c->item_count; i++){
        for(int j = i + 1; j < c->item_count; j++){
            if(strcmp(c->items[i].pid, c->items[j].pid) > 0){
                CartItem temp = c->items[i];
                c->items[i] = c->items[j];
                c->items[j] = temp;
            }
        }
    }
    for(int i = 0; i < c->item_count; i++){
        Product *p = find_product(store, c->items[i].pid);
        int qty = c->items[i].qty;
        if(p->selling_pri == -1){
            printf("ERR NO_PRICE\n");
            return;
        }
        int all_batch_qty = 0;
        for(Batch *b = p->batch_head; b != NULL; b = b->next){
            all_batch_qty += b->batch_qty;
        }
        if(all_batch_qty < qty){
            printf("ERR INSUFFICIENT %s\n", p->product);
            return;
        }
        if(all_batch_qty < c->items[i].qty){
            printf("ERR INSUFFICIENT %s\n", p->product);
            return;
        }
    }

    printf("RECEIPT %s\n", cid);
    int buy_a = 0;
    if(store->promo.active == 1){
        for(int i = 0; i < c->item_count; i++){
            if(strcmp(c->items[i].pid, store->promo.prod_a) == 0){
                buy_a = c->items[i].qty;
            }
        }
    }
    int promo_triggered = (store->promo.active == 1 && buy_a >= store->promo.N);

    int total = 0, cost = 0, subtotal = 0;
    for(int i = 0; i < c->item_count; i++){
        Product *p = find_product(store, c->items[i].pid);
        int qty = c->items[i].qty;
        if(promo_triggered && strcmp(p->product, store->promo.prod_b) == 0){
            subtotal = (qty * p->selling_pri * store->promo.P + 50) / 100;
            printf("  %s x%d @%d *%d%% = %d\n", p->product, qty, p->selling_pri, store->promo.P, subtotal);
        }else{
            subtotal = p->selling_pri * qty;
            printf("  %s x%d @%d = %d\n", p->product, qty, p->selling_pri, subtotal);
        }
        total += subtotal;
        int need = qty;
        while(need > 0 && p->batch_head != NULL){
            Batch *b = p->batch_head;
            if(b->batch_qty <= need){
                cost += b->batch_qty * b->unit_cost;
                need -= b->batch_qty;
                p->batch_head = b->next;
                if(p->batch_head == NULL){
                    p->batch_tail = NULL;
                }
                free(b);
            }else{
                cost += need * b->unit_cost;
                b->batch_qty -= need;
                need = 0;
            }
        }
    }
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    int want_gift = total / 1000;
    int gift_cost = 0;
    if(want_gift == 0){
        printf("GIFT none\n");
    }else{
        int rem = want_gift;
        while(rem > 0){
            Product *best_gift = NULL;
            int best_margin = 0;
            for(Product *cand = store->prod_head; cand != NULL; cand = cand->next){
                if(cand->selling_pri >= 0 && cand->batch_head != NULL){
                    int margin = cand->selling_pri - cand->batch_head->unit_cost;
                    if(best_gift == NULL || margin < best_margin){
                        best_gift = cand;
                        best_margin = margin;
                    }
                }
            }
            if(best_gift == NULL){
                break;
            }
            Batch *b = best_gift->batch_head;
            printf("GIFT %s @%d\n", best_gift->product, b->unit_cost);
            gift_cost += b->unit_cost;
            b->batch_qty -= 1;
            rem -= 1;
            if(b->batch_qty == 0){
                best_gift->batch_head = b->next;
                if(best_gift->batch_head == NULL){
                    best_gift->batch_tail = NULL;
                }
                free(b);
            }
        }
        if(rem > 0){
            printf("GIFT_SHORT %d\n", rem);
        }
    }

    printf("PROFIT %d\n", total - cost - gift_cost);
    store->revenue += total;
    store->cogs += cost;
    store->gift_cost += gift_cost;
}

void cmd_promo(Store *store, const char *prod_a, int n, const char *prod_b, int p){
    if(find_product(store, prod_a) == NULL || find_product(store, prod_b) == NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    if(n <= 0 || p <= 0 || p > 100){
        printf("ERR INVALID_QTY\n");
        return;
    }
    store->promo.active = 1;
    strncpy(store->promo.prod_a, prod_a, MAX_ID_LEN - 1);
    store->promo.prod_a[MAX_ID_LEN - 1] = '\0';
    strncpy(store->promo.prod_b, prod_b, MAX_ID_LEN - 1);
    store->promo.prod_b[MAX_ID_LEN - 1] = '\0';
    store->promo.N = n;
    store->promo.P = p;
    printf("OK PROMO\n");
}
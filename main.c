#include "store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {

    Store store;
    store_init(&store);
    char filename[128] = {};
    char command[32] = {};
    char pid[16] = {};
    int price;
    char cid[MAX_ID_LEN] = {};
    int qty;
    char prod_a[MAX_ID_LEN] = {};
    char prod_b[MAX_ID_LEN] = {};
    int n, p;

    while(scanf("%31s", command) == 1){
        if(strcmp(command, "IMPORT") == 0){
            scanf("%127s", filename);
            cmd_import(&store, filename);
        }else if(strcmp(command, "QUIT") == 0){
            printf("BYE\n");
            store_free_all(&store);
            break;
        }else if(strcmp(command, "PRICE") == 0){
            scanf("%15s %d", pid, &price);
            cmd_price(&store, pid, price);
        }else if(strcmp(command, "QUERY") == 0){
            scanf("%15s", pid);
            cmd_query(&store, pid);
        }else if(strcmp(command, "REPORT") == 0){
            cmd_report(&store);
        }else if(strcmp(command, "SAVE") == 0){
            scanf("%127s", filename);
            cmd_save(&store, filename);
        }else if(strcmp(command, "LOAD") == 0){
            scanf("%127s", filename);
            cmd_load(&store, filename);
        }else if(strcmp(command, "CART") == 0){
            scanf("%15s", cid);
            cmd_cart(&store, cid);
        }else if(strcmp(command, "ADD") == 0){
            scanf("%15s %15s %d", cid, pid, &qty);
            cmd_add(&store, cid, pid, qty);
        }else if(strcmp(command, "CHECKOUT") == 0){
            scanf("%15s", cid);
            cmd_checkout(&store, cid);
        }else if(strcmp(command, "PROMO") == 0){
            scanf("%15s %d %15s %d", prod_a, &n, prod_b, &p);
            cmd_promo(&store, prod_a, n, prod_b, p);
        }
    }

    store_free_all(&store);
    return 0;
}
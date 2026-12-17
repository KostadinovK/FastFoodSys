#include "core/menu_seed.h"

static const MenuItem seed[] = {
    {101, CAT_BURGER,  1, 450, "Classic Burger"},
    {102, CAT_BURGER,  1, 500, "Cheeseburger"},
    {103, CAT_BURGER,  1, 690, "Double Bacon Burger"},
    {104, CAT_BURGER,  1, 520, "Crispy Chicken Burger"},
    {105, CAT_BURGER,  1, 480, "Veggie Burger"},
    {201, CAT_DRINK,   1, 180, "Cola"},
    {202, CAT_DRINK,   1, 180, "Orange Soda"},
    {203, CAT_DRINK,   1, 200, "Lemonade"},
    {204, CAT_DRINK,   1, 320, "Vanilla Milkshake"},
    {205, CAT_DRINK,   1, 150, "Coffee"},
    {301, CAT_DESSERT, 1, 220, "Apple Pie"},
    {302, CAT_DESSERT, 1, 280, "Ice Cream Sundae"},
    {303, CAT_DESSERT, 1, 250, "Chocolate Brownie"},
    {304, CAT_DESSERT, 1, 160, "Glazed Donut"}
};

const MenuItem *menu_seed_items(int *count) {
    *count = (int)(sizeof(seed) / sizeof(seed[0]));
    return seed;
}

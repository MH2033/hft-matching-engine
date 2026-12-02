#pragma once
#include "order.hpp"

class Level {
private:
    Price price_;
    Quantity tot_;
    OrderPointers orders_;
};
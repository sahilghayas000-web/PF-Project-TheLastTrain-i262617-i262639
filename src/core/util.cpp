#include "util.h"
#include <iostream>
using namespace std;

int clampInt(int val, int minVal, int maxVal) {
    int clampedValue = val;
    if (clampedValue < minVal) {
        clampedValue = minVal;
    } else if (clampedValue > maxVal) {
        clampedValue = maxVal;
    }
    return clampedValue;
}
void trimWhitespace(char* str) {
    int start = 0;
    while (str[start] == ' ' || str[start] == '\t' || str[start] == '\n' || str[start] == '\r') {
        start++;
    }
    int end = start;
    while (str[end] != '\0') {
        end++;
    }
    while (end > start && (str[end - 1] == ' ' || str[end - 1] == '\t' || str[end - 1] == '\n' || str[end - 1] == '\r')) {
        end--;
    }
    int i = 0;
    while (start < end) {
        str[i] = str[start];
        i++;
        start++;
    }
    str[i] = '\0';
}
bool stringEquals(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i])
            return false;
        i++;
    }
    return a[i] == b[i];
}
void printHeader(const char* title) {
    cout << "\n==== " << title << " ===="<< endl;
}
void clearScreen() {
    cout << endl<< endl;
}

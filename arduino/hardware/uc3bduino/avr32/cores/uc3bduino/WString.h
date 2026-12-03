/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdlib.h>
#include <string.h>
/* Small owning Arduino String subset. Allocation uses the bounded core heap.
 * Allocation failure produces an empty string. No exceptions or STL required.
 */
class String {
public:
    String(const char *text = "") : data_(0) { assign(text); }
    String(const String &other) : data_(0) { assign(other.c_str()); }
    ~String() { free(data_); }
    String &operator=(const String &other) { if (this != &other) { assign(other.c_str()); } return *this; }
    String &operator=(const char *text) { assign(text); return *this; }
    const char *c_str() const { return data_ ? data_ : ""; }
    unsigned int length() const { return (unsigned int)strlen(c_str()); }
    void toCharArray(char *out, unsigned int size) const {
        if (out && size) { size_t n = strlen(c_str()); if (n >= size) { n = size-1; } memcpy(out,c_str(),n); out[n] = 0; }
    }
    bool operator==(const char *other) const { return strcmp(c_str(),other ? other : "") == 0; }
    bool operator!=(const char *other) const { return !(*this == other); }
private:
    char *data_;
    void assign(const char *text) {
        if (!text) { text = ""; }
        size_t n = strlen(text);
        char *next = n ? (char *)malloc(n+1) : 0;
        if (next) { memcpy(next,text,n+1); }
        free(data_); data_ = next;
    }
};

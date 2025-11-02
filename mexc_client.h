//
// Created by Kevin Todd on 31/10/2025.
//

#ifndef CRYPTO_EXCHANGE_CLIENT_MEXC_CLIENT_H
#define CRYPTO_EXCHANGE_CLIENT_MEXC_CLIENT_H

#include <cstddef>

class mexc_client {
public:
    explicit mexc_client(std::size_t max_messages = 5);

    void start() const;

private:
    std::size_t max_messages_;
};

#endif // CRYPTO_EXCHANGE_CLIENT_MEXC_CLIENT_H

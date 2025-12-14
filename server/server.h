#ifndef SERVER_H

#define SERVER_H
#define _WIN32_WINNT 0x0601

#include <iostream>
#include <boost/asio.hpp>
#include <mutex>
#include <string>
#include <unordered_map>



using boost::asio::ip::tcp;


struct Session {
    std::mutex mtex{};

    std::shared_ptr<tcp::socket> socket;

    size_t bytes_read {};

    uint32_t data_size {};

    std::string fnamedata {};

    uint32_t file_name_size {};

    std::string data_buf{};

    
};

using cache_t = std::unordered_map<tcp::socket*, std::unique_ptr<Session>>;


void read_fn_size(cache_t& , std::shared_ptr<tcp::socket>, tcp::acceptor&);
void accept_connection(tcp::acceptor& , cache_t& );


#endif //SERVER_H

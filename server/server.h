#ifndef SERVER_H

#define SERVER_H

#include <iostream>
#include <boost/asio.hpp>
#include <mutex>
#include <string>
#include <unordered_map>


using boost::asio::ip::tcp;




enum class State {
    FN_SIZE = 0,    // Read file name's size
    FN_DATA,    // Read file name
    D_SIZE,     // Read file's data size
    END,        // Read file data and end the session
};


struct Session {
    std::mutex mtex{};
    State state {State::FN_SIZE};
    size_t data_size {};
    uint8_t file_name_size {};
    std::string data_buf{};
    bool ended {false};
};

using cache_t = std::unordered_map<std::shared_ptr<tcp::socket>, std::unique_ptr<Session>>;





#endif //SERVER_H

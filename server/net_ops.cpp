#include "server.h"



void close_connection(cache_t& cache, Session& sess, tcp::acceptor& acp)
{


    boost::system::error_code cancels{};

    sess.socket->cancel(cancels);
    sess.socket->shutdown(tcp::socket::shutdown_both, cancels);
    sess.socket->close(cancels);

    cache.erase(sess.socket.get());

    std::cout << "Closed the connection\n";
}


void read_f_data(cache_t& cache, std::shared_ptr<tcp::socket> sock, tcp::acceptor& acp)
{

    Session& sess = *cache[sock.get()];
    sess.data_buf.resize(sess.data_size);

    sess.socket->async_read_some(
        boost::asio::buffer(sess.data_buf, sess.data_size),
        [sock, &sess, &cache, &acp](boost::system::error_code ec, std::size_t bt)
        {
            if(ec) {
                if(ec == boost::asio::error::eof)
                    std::cerr << "Client closed connection early!\n";
                else
                    std::cerr << "Read error: " << ec.message() << "\n";
                return;
            }

            sess.bytes_read += bt;
                                    
            if(sess.bytes_read < sess.data_size)
            {
                read_f_data(cache, sock, acp);
            }
            else
            {
                sess.bytes_read = 0;

                std::cout << "data: " << sess.data_buf << '\n';

                // write file data and close the connection
            }


        });
    accept_connection(acp, cache);




}

void read_f_size(cache_t& cache, std::shared_ptr<tcp::socket> sock, tcp::acceptor& acp)
{
    Session& sess = *cache[sock.get()];

    boost::asio::async_read(
        *(sock),
        boost::asio::buffer(&sess.data_size, sizeof(sess.data_size)),
        [sock, &cache, & sess, &acp](boost::system::error_code ec, std::size_t bt)
        {

            if(ec) {
                if(ec == boost::asio::error::eof)
                    std::cerr << "Client closed connection early!\n";
                else
                    std::cerr << "Read error: " << ec.message() << "\n";
                return;
            }

            std::cout << "data size: " << sess.data_size << '\n';

            read_f_data(cache, sock, acp);

        });

    accept_connection(acp, cache);

}


void read_fn_data(cache_t& cache, std::shared_ptr<tcp::socket> sock, tcp::acceptor& acp)
{
    Session& sess = *cache[sock.get()];
    sess.fnamedata.resize(sess.file_name_size);

    sess.socket->async_read_some(
        boost::asio::buffer(sess.fnamedata, sess.file_name_size),
        [sock, &sess, &cache, &acp](boost::system::error_code ec, std::size_t bt)
        {
            sess.bytes_read += bt;
                                    
            if(sess.bytes_read < sess.file_name_size)
            {
                read_fn_data(cache, sock, acp);
            }
            else
            {
                sess.bytes_read = 0;

                std::cout << "file name data: " << sess.fnamedata << '\n';

                // create the file


                read_f_size(cache, sock, acp);
            }


        });
    accept_connection(acp, cache);

}


void read_fn_size(cache_t& cache, std::shared_ptr<tcp::socket> sock, tcp::acceptor& acp)
{
    Session& sess = *cache[sock.get()];


    boost::asio::async_read(
        *(sock),
        boost::asio::buffer(&sess.file_name_size, sizeof(sess.file_name_size)),
        [sock, &cache, & sess, &acp](boost::system::error_code ec, std::size_t bt)
        {
            if(ec) {
                if(ec == boost::asio::error::eof)
                    std::cerr << "Client closed connection early!\n";
                else
                    std::cerr << "Read error: " << ec.message() << "\n";
                return;
            }

            std::cout << "file name size: " << sess.file_name_size << '\n';

            read_fn_data(cache, sock, acp);

        });

    accept_connection(acp, cache);
}
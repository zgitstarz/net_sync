#include "net_ops.h"

void read_fn_size(Session& sess, std::shared_ptr<tcp::socket> sock)
{
    boost::asio::async_read(
        *sock,
        boost::asio::buffer(&sess.file_name_size, sizeof(sess.file_name_size)),
        boost::asio::transfer_exactly(1),
        [&sess, sock](boost::system::error_code ec, std::size_t bt)
        {
            std::cout << "file name size: " << sess.file_name_size << std::endl;
            if(ec)
            {
                std::cerr << "Failed to read file name size: " << ec.what() << std::endl;
            }

            read_fn_data(sess, sock);

        });
}


void read_fn_data(Session& sess, std::shared_ptr<tcp::socket> sock)
{
    boost::asio::async_read(
        *sock,
        boost::asio::buffer(sess.data_buf, sess.file_name_size),
        boost::asio::transfer_exactly(sess.file_name_size),
        [&sess](boost::system::error_code ec, std::size_t bt)
        {
            std::cout << "File name data: " << sess.data_buf << std::endl;
            if(ec){
                std::cerr << "Failed to read file name data: " << ec.what() << std::endl;
            }
        });
}


void read_f_size(Session& sess, std::shared_ptr<tcp::socket> sock)
{

}


void read_f_data(Session& sess, std::shared_ptr<tcp::socket> sock)
{

}
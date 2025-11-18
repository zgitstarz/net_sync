#include "server.h"

void accept_connection(tcp::acceptor&, cache_t&);

void usage()
{
    std::cout << "Server: .exe\n-p {port number}\n-t {number of workers}\n-c {number of parallel connections}\n-h/--help {get help}" << std::endl;
}


void increment_state(State& s)
{
    s = static_cast<State>(static_cast<int>(s) + 1);

}

bool is_bytes_available(const std::shared_ptr<tcp::socket>& sock, std::size_t bytes)
{
    if(bytes >= sock->available())
    {
        return true;
    }

    return false;
}

void close_connection(tcp::socket& sock)
{
    boost::system::error_code cancels{};

    sock.cancel(cancels);
    sock.shutdown(tcp::socket::shutdown_both, cancels);
    sock.close(cancels);
}

void accept_new_connection(tcp::acceptor& acp, cache_t& sc)
{
    boost::asio::post(acp.get_executor(), [&acp, &sc]{
        accept_connection(acp, sc);
    });
}

#include <fstream>


void accept_connection(tcp::acceptor& acp, cache_t& session_cache)
{
    
    std::shared_ptr<tcp::socket> sock = std::make_shared<tcp::socket>(acp.get_executor());
    

    acp.async_accept(*sock, [&acp, sock, &session_cache](boost::system::error_code ec){

        if(ec)
        {
            std::cerr << "Accept Error: Connection could not be made" << std::endl;
            accept_new_connection(acp, session_cache);
            return;
        }

        

        if(session_cache.find(sock) == session_cache.end()){
            session_cache.emplace(sock, std::make_unique<Session>());
        }

        Session& sess = *session_cache[sock];

        std::unique_lock<std::mutex> lock(sess.mtex, std::try_to_lock);

        if(!lock.owns_lock()){
            // Retry accepting a new connection if mutex is busy
            accept_new_connection(acp, session_cache);
            
            return;
        }


        if(sess.ended)
        {
            return;
        }




        switch(sess.state){
            case State::FN_SIZE:
                boost::asio::async_read(
                    *sock,
                    boost::asio::buffer(&sess.file_name_size, sizeof(sess.file_name_size)),
                    boost::asio::transfer_exactly(1),
                    [&sess, sock = sock](boost::system::error_code ec, std::size_t bt)
                {
                    std::ofstream out{"Size.txt"};
                    out << sess.file_name_size;
                    std::cout << "file name size: " << sess.file_name_size << std::endl;
                    if(ec)
                    {
                        std::cerr << "Failed to read file name size: " << ec.what() << std::endl;
                    }

                });
                break;

            case State::FN_DATA:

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
                break;

            case State::D_SIZE:
                break;

            case State::END:
                sess.ended = true;

                session_cache.erase(sock);

                close_connection(*sock);
                // Create new acception
                accept_new_connection(acp, session_cache);
                return;
        };

        increment_state(sess.state);

        accept_new_connection(acp, session_cache);
    });
}




int main(int argc, char **argv)
{

    int port {8000};
    int workers_n {5};
    int connections {5};
    cache_t session_cache {};

    try{

        for(int i = 1; i < argc; i++)
        {
            if(!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h"))
            {
                usage();
                return 0;
            }
            else if(!strcmp(argv[i], "-p"))
            {
                if(++i >= argc)
                {
                    throw std::runtime_error("Error: Too few arguments");
                }
                port = std::stoi(argv[++i]);
            }
            else if(!strcmp(argv[i], "-t"))
            {
                if(++i >= argc)
                {
                    throw std::runtime_error("Error: Too few arguments");
                }
                workers_n = std::stoi(argv[++i]);
            }
            else if(!strcmp(argv[i], "-c"))
            {
                if(++i >= argc)
                {
                    throw std::runtime_error("Error: Too few arguments");
                }
                connections = std::stoi(argv[++i]);
            }
            else{
                throw std::runtime_error("Error: unknown argument was passed");
            }

        }

        if(connections > workers_n)
        {
            throw std::runtime_error("Connections can't be more than workers");
        }

        if(port <= 1023)
        {
            throw std::runtime_error("Invalid port number: port number should be above 1023");
        }

        if(workers_n <= 0)
        {
            throw std::runtime_error("Invalid workers number");
        }


        std::cout << "Starting server on port " << port << " with " << workers_n
        << " workers" << " and " << connections << " parallel connections "<< std::endl;
   
        boost::asio::thread_pool thp(workers_n);

        tcp::acceptor acp(thp, tcp::endpoint(tcp::v4(), port));

        session_cache.reserve(connections);

        for(int i = 0; i < connections; i++)
        {
            accept_connection(acp, session_cache);
        }
        
        thp.join();

    }
    catch(std::exception& e)
    {
        std::cout << e.what() << std::endl;
    }

    return 0;
}
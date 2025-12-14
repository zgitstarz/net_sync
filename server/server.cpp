#define _WIN32_WINNT 0x0601

#include "server.h"


void usage()
{
    std::cout << "Server: .exe\n-p {port number}\n-t {number of workers}\n-c {number of parallel connections}\n-h/--help {get help}" << std::endl;
}




void accept_connection(tcp::acceptor& acp, cache_t& session_cache)
{
    
    std::shared_ptr<tcp::socket> sock = std::make_shared<tcp::socket>(acp.get_executor());
    

    acp.async_accept(*sock, [&acp, sock, &session_cache](boost::system::error_code ec){

        if(ec)
        {
            std::cerr << "Accept Error: Connection could not be made" << std::endl;
            accept_connection(acp, session_cache);
            return;
        }

            

        if(session_cache.find(sock.get()) == session_cache.end())
        {
            session_cache.emplace(sock.get(), std::make_unique<Session>());
        }

        Session& sess = *session_cache[sock.get()];

        sess.socket = sock;



        read_fn_size(session_cache, sock, acp);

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
                port = std::stoi(argv[i]);
            }
            else if(!strcmp(argv[i], "-t"))
            {
                if(++i >= argc)
                {
                    throw std::runtime_error("Error: Too few arguments");
                }
                workers_n = std::stoi(argv[i]);
            }
            else if(!strcmp(argv[i], "-c"))
            {
                if(++i >= argc)
                {
                    throw std::runtime_error("Error: Too few arguments");
                }
                connections = std::stoi(argv[i]);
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
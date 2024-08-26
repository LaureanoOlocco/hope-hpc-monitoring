// void get_ip(const struct sockaddr_storage& clientAddr, char* ipstr){
//     if (clientAddr.ss_family == AF_INET)
//     {
//         struct sockaddr_in* s = (struct sockaddr_in*)&clientAddr;
//         inet_ntop(AF_INET, &s->sin_addr, ipstr, INET_ADDRSTRLEN);
//     }
//     else
//     {
//         struct sockaddr_in6* s = (struct sockaddr_in6*)&clientAddr;
//         inet_ntop(AF_INET6, &s->sin6_addr, ipstr, INET6_ADDRSTRLEN);
//     }
// }

// void log_events(const struct sockaddr_storage& clientAddr, const std::string& eventType){
//     std::ofstream logfile("server_log.log", std::ios_base::app);
//     if (!logfile.is_open())
//     {
//         std::cerr << "Error opening log file." << std::endl;
//         return;
//     }

//     time_t t;
//     struct tm* tm;
//     char timestamp[80];

//     // current time
//     t = time(NULL);
//     if (t == -1)
//     {
//         perror("Error getting time");
//         exit(EXIT_FAILURE);
//     }
//     // local time
//     tm = localtime(&t);
//     if (tm == NULL)
//     {
//         perror("Error getting time");
//         exit(EXIT_FAILURE);
//     }

//     // Wed Mar 07 12:27:29 2012
//     strftime(timestamp, sizeof(timestamp), "%a %b %d %H:%M:%S %Y", tm);

//     char ipstr[INET6_ADDRSTRLEN];
//     get_ip(clientAddr, ipstr);

//     logfile << timestamp << ", " << eventType << " from client (" << ipstr << ")";

//     logfile << std::endl;

//     logfile.close();
// }
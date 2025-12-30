#include "common.h"

int clientSock;
bool isRunning = true;
string myCampusID;
int myUdpPort = 0; 

void udpBroadcastListener() {
    int udpSock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in myAddr;
    myAddr.sin_family = AF_INET;
    myAddr.sin_port = htons(0); 
    myAddr.sin_addr.s_addr = INADDR_ANY;

    bind(udpSock, (struct sockaddr*)&myAddr, sizeof(myAddr));

    socklen_t len = sizeof(myAddr);
    getsockname(udpSock, (struct sockaddr*)&myAddr, &len);
    myUdpPort = ntohs(myAddr.sin_port);

    char buffer[BUFF_MAX];
    while(isRunning) {
        memset(buffer, 0, BUFF_MAX);
        int n = recvfrom(udpSock, buffer, BUFF_MAX, 0, NULL, NULL);
        if (n > 0) {
            string msg = buffer;
            if (msg.find("BROADCAST:") != -1) {
                cout << endl << MAGENTA << "****************************************" << RESET << endl;
                cout << MAGENTA << " ALERT: " << msg.substr(10) << RESET << endl;
                cout << MAGENTA << "****************************************" << RESET << endl;
                cout << "Choice (1:Send, 2:Exit): ";
                cout.flush();
            }
        }
    }
}

void heartbeatPulse() {
    int udpSock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT_UDP_SERVER);
    inet_pton(AF_INET, HOST_IP, &serverAddr.sin_addr);

    while(isRunning) {
        string pulse = "PULSE:" + myCampusID;
        sendto(udpSock, pulse.c_str(), pulse.length(), 0, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
        this_thread::sleep_for(chrono::seconds(5));
    }
}

void tcpReceiver() {
    char buffer[BUFF_MAX];
    while (isRunning) {
        memset(buffer, 0, BUFF_MAX);
        if (recv(clientSock, buffer, BUFF_MAX, 0) <= 0) {
            cout << RED << "\n[!] Connection Lost." << RESET << endl;
            exit(0);
        }
        string sender = buffer;

        memset(buffer, 0, BUFF_MAX);
        recv(clientSock, buffer, BUFF_MAX, 0);
        string msg = buffer;

        cout << endl << CYAN << "+---- " << sender << " says: ----+" << RESET << endl;
        cout << "  " << msg << endl;
        cout << CYAN << "+---------------------------+" << RESET << endl;
        cout << "Choice (1:Send, 2:Exit): ";
        cout.flush();
    }
}

int main() {
    system("clear");
    printHeader("CAMPUS LINK TERMINAL");

    thread t3(udpBroadcastListener);
    t3.detach();
    this_thread::sleep_for(chrono::milliseconds(100));

    while (true) {
        clientSock = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(PORT_TCP);
        inet_pton(AF_INET, HOST_IP, &serverAddr.sin_addr);

        if (connect(clientSock, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            cout << RED << "Waiting for server..." << RESET << endl;
            sleep(3);
            close(clientSock);
            continue;
        }

        string myPass;
        cout << endl << "--- LOGIN ---" << endl;
        cout << "Campus ID : "; cin >> myCampusID;
        cout << "Password  : "; cin >> myPass;

        send(clientSock, myCampusID.c_str(), myCampusID.length(), 0);
        sleep(1); 
        send(clientSock, myPass.c_str(), myPass.length(), 0);
        sleep(1);
        string p = to_string(myUdpPort);
        send(clientSock, p.c_str(), p.length(), 0);

        char buff[BUFF_MAX]; 
        memset(buff, 0, BUFF_MAX);
        if(recv(clientSock, buff, BUFF_MAX, 0) <= 0) continue;

        string response = buff;
        if (response == "OK") {
            cout << GREEN << "[✔] Login Success!" << RESET << endl;
            sleep(1);
            break; 
        } else {
            cout << RED << "[X] Login Failed." << RESET << endl;
            close(clientSock);
        }
    }

    system("clear");
    printHeader("LOGGED IN: " + myCampusID);
    
    thread t1(tcpReceiver); t1.detach();
    thread t2(heartbeatPulse); t2.detach();

    int choice;
    while (isRunning) {
        printDivider();
        cout << "1. Send Message" << endl;
        cout << "2. Exit" << endl;
        cout << "Choice (1:Send, 2:Exit): ";
        
        cin >> choice;
        cin.ignore(); 
        
        if (choice == 1) {
            string target, message;
            
            while(true) {
                cout << "Target Campus: "; 
                getline(cin, target);
                
                if (isValidCampus(target)) {
                    if (target == myCampusID) {
                        cout << RED << "Cannot msg yourself." << RESET << endl;
                    } else {
                        break; 
                    }
                } else {
                    cout << RED << "Invalid Campus." << RESET << endl;
                }
            }

            cout << "Message: "; getline(cin, message);
            
            send(clientSock, target.c_str(), target.length(), 0);
            sleep(1); 
            send(clientSock, message.c_str(), message.length(), 0);
        } 
        else if (choice == 2) {
            isRunning = false; close(clientSock); break;
        }
    }
    return 0;
}

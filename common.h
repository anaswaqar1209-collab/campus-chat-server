#ifndef COMMON_H
#define COMMON_H

#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <thread>
#include <mutex>

using namespace std;

const char* HOST_IP = "127.0.0.1";
const int PORT_TCP = 9001;          
const int PORT_UDP_SERVER = 9002;
const int BUFF_MAX = 1024;
const int MAX_STATIONS = 10;

// Simple Colors
const string RESET  = "\033[0m";
const string RED    = "\033[31m";
const string GREEN  = "\033[32m";
const string YELLOW = "\033[33m";
const string BLUE   = "\033[34m";
const string MAGENTA= "\033[35m";
const string CYAN   = "\033[36m";

void printHeader(string title) {
    cout << endl;
    cout << BLUE << "========================================" << RESET << endl;
    cout << "      " << title << endl;
    cout << BLUE << "========================================" << RESET << endl;
}

void printDivider() {
    cout << BLUE << "----------------------------------------" << RESET << endl;
}

bool isValidCampus(string name) {
    string allowed[6] = {"Lahore", "Faisalabad", "Karachi", "Islamabad", "Multan", "Peshawar"};
    for (int i = 0; i < 6; i++) {
        if (allowed[i] == name) return true;
    }
    return false;
}

#endif

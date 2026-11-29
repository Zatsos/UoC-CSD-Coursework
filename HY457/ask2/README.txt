Build Instructions:


Compile the project:
make
Clean build files:
make clean


Execution Monitoring:


Compile a test executable:
gcc tests/pha_simple.c -o tests/pha_simple

Run
./security-suite --monitor ./tests/pha_simple

The generated report is stored in:
output/report.txt


Connection Monitoring:


Compile the connection test:
gcc tests/pha_connect.c -o tests/pha_connect

Run
./security-suite --monitor ./tests/pha_connect


HTTP sendto Monitoring

Compile the HTTP sendto test:
gcc tests/pha_sendto_http.c -o tests/pha_sendto_http

Run
./security-suite --monitor ./tests/pha_sendto_http


Reverse DNS Resolution

Resolve IP addresses stored in a report:
./security-suite --resolve ./output/report.txt


PCAP Traffic Analyzer
Run the analyzer on a PCAP file:

./security-suite --analyze ./tests/chargen-tcp.pcap 176.126.243.198

The analyzer supports:
Ethernet packets
IPv4 packets
TCP packets
UDP packets

LD_PRELOAD File Monitoring

Compile the file monitoring test:

gcc tests/pha_file.c -o tests/pha_file

Run:

LD_PRELOAD=./logger.so ./tests/pha_file

The generated log file is:

logger.report.txt

DNS Monitoring


Compile the DNS test:
gcc tests/pha_dns.c -o tests/pha_dns

Run
LD_PRELOAD=./logger.so ./tests/pha_dns

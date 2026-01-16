# Overview
This project implements a simple HTTP/1.1 web proxy with optional caching capabilities. The proxy listens on a specified port, accepts incoming HTTP GET requests, and forwards these requests to the appropriate origin servers. It then relays the responses back to the clients.

Key features include:
- Basic Proxy Functionality: Forwarding requests and responses between clients and servers.
- Naive Caching: Caching responses to improve efficiency, with cache eviction strategies.
- Valid Caching: Respecting caching directives such as Cache-Control headers for more accurate caching behavior.
- Cache Expiration: Handling response expiration based on max-age directives.

## Setup
- Install WSL (Windows Subsystem for Linux).
- Use the following to test. [-c] is optional.

Run the first line in a terminal, and the second line in another terminal.
- $ wsl ./htproxy -p 8080 [-c]
- $ wsl curl -x localhost:8080 http://www.washington.edu
- The first terminal should now be displaying some information about the request.

Additional (Informational) Commands
- The following commands demonstrate connecting through the VPN using GlobalProtect. These are for reference only and are not expected to work in your testing environment:
  - Connect with unimelb vpn using global protect
  - $ wsl curl -X POST http://unimelb-comp30023-2025.cloud.edu.au/seed -H "Content-Type: text/plain" --data "30023"
  - $ wsl curl -x localhost:8080 http://unimelb-comp30023-2025.cloud.edu.au/gen/10000
#!/usr/bin/env/python3

import sys

sys.stdout.write(
    "HTTP/1.1 200 OK\r\n"
    "Content-Type: text/html\r\n"
    "Connection: close\r\n"
    "\r\n"  # end of headers
    "<html>\r\n"
    "<body>\r\n"
    "<h1>YEE FUCKIN HAAW</h1>\r\n"
    "<p>this is a test</p>\r\n"
    "</body>\r\n"
    "</html>\r\n"
)
sys.stdout.flush()

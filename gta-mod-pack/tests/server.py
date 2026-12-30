import http.server
class H(http.server.BaseHTTPRequestHandler):
    protocol_version="HTTP/1.1"
    def log_message(self,*a):pass
    def do_GET(self):
        if self.path=="/plain": b=b'{"a":1}';self.send_response(200);self.send_header("Content-Length",str(len(b)));self.end_headers();self.wfile.write(b)
        elif self.path=="/chunked": self.send_response(200);self.send_header("Transfer-Encoding","chunked");self.end_headers();self.wfile.write(b"7\r\nhello, \r\n9\r\nall of it\r\n0\r\n\r\n")
        else: self.send_response(404);self.send_header("Content-Length","0");self.end_headers()
    def do_POST(self):
        b=(self.headers["Content-Length"]+" "+self.headers["X-PLDMGR-Request"]).encode();self.send_response(200);self.send_header("Content-Length",str(len(b)));self.end_headers();self.wfile.write(b)
http.server.HTTPServer(("127.0.0.1",18999),H).serve_forever()

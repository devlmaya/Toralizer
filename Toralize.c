#include "Toralize.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

Req *request(const char *dstip, const int dsport) {
  Req *req;

  req = calloc(1, reqsize);
  if (!req) {
    perror("calloc");
    return NULL;
  }

  req->vn = 4;
  req->cd = 1;
  req->dstport = htons(dsport);
  req->dstip = inet_addr(dstip);
  snprintf((char *)req->userid, sizeof(req->userid), "%s", USERNAME);

  return req;
}

int main(int argc, char *argv[]) {
  char *host;
  int port, s;
  struct sockaddr_in sock;
  Req *req;
  Res *res;
  char buf[ressize];
  int success;
  char tmp[512];

  if (argc < 3) {
    fprintf(stderr, "Usage: %s <ipv4_host> <port>\n", argv[0]);
    return -1;
  }

  host = argv[1];
  port = atoi(argv[2]);

  s = socket(AF_INET, SOCK_STREAM, 0);
  if (s < 0) {
    perror("Socket");
    return -1;
  }

  sock.sin_family = AF_INET;
  sock.sin_port = htons(PROXYPORT);
  sock.sin_addr.s_addr = inet_addr(PROXY);

  if (connect(s, (struct sockaddr *)&sock, sizeof(sock)) < 0) {
    perror("connect");
    close(s);
    return -1;
  }

  printf("Connected to Proxy\n");

  req = request(host, port);
  if (!req) {
    close(s);
    return -1;
  }

  if (write(s, req, reqsize) < 0) {
    perror("write");
    free(req);
    close(s);
    return -1;
  }

  memset(buf, 0, ressize);
  if (read(s, buf, ressize) < 1) {
    perror("Read");
    free(req);
    close(s);
    return -1;
  }

  res = (Res *)buf;
  success = (res->cd == 90);
  if (!success) {
    fprintf(stderr, "Unable to traverse the proxy, error code: %d\n", res->cd);
    close(s);
    free(req);
    return -1;
  }

  printf("Successfully Connected through the proxy %s:%d\n", host, port);

  memset(tmp, 0, sizeof(tmp));
  snprintf(tmp, sizeof(tmp) - 1,
           "HEAD / HTTP/1.0\r\n"
           "Host: %s\r\n"
           "\r\n",
           host);
  if (write(s, tmp, strlen(tmp)) < 0) {
    perror("write");
    close(s);
    free(req);
    return -1;
  }

  memset(tmp, 0, sizeof(tmp));
  if (read(s, tmp, sizeof(tmp) - 1) < 0) {
    perror("read");
    close(s);
    free(req);
    return -1;
  }

  printf("'%s'\n", tmp);

  close(s);
  free(req);

  return 0;
}

#include "Toralize.h"
#include <arpa/inet.h>
#include <dlfcn.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

Req *request(struct sockaddr_in *sock2) {
  Req *req;

  req = calloc(1, reqsize);
  if (!req) {
    perror("calloc");
    return NULL;
  }

  req->vn = 4;
  req->cd = 1;
  req->dstport = sock2->sin_port;
  req->dstip = sock2->sin_addr.s_addr;
  snprintf((char *)req->userid, sizeof(req->userid), "%s", USERNAME);

  return req;
}

int connect(int s2, const struct sockaddr *sock2, socklen_t addrlen) {
  int s;
  struct sockaddr_in sock;
  Req *req;
  Res *res;
  char buf[ressize];
  int success;
  char tmp[512];
  int (*p)(int, const struct sockaddr *, socklen_t);

  p = dlsym(RTLD_NEXT, "connect");
  const struct sockaddr_in *in = (const struct sockaddr_in *)sock2;
  if (sock2->sa_family != AF_INET ||
      in->sin_addr.s_addr == htonl(INADDR_LOOPBACK)) {
    return p(s2, sock2, addrlen);
  }

  s = socket(AF_INET, SOCK_STREAM, 0);
  if (s < 0) {
    perror("Socket");
    return -1;
  }

  sock.sin_family = AF_INET;
  sock.sin_port = htons(PROXYPORT);
  sock.sin_addr.s_addr = inet_addr(PROXY);

  if (p(s, (struct sockaddr *)&sock, sizeof(sock)) < 0) {
    perror("connect");
    close(s);
    return -1;
  }

  printf("Connected to Proxy\n");
  req = request((struct sockaddr_in *)sock2);
  write(s, req, reqsize);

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

  printf("Connected through the proxy\n");

  dup2(s, s2);
  free(req);

  return 0;
}

/* N12 root UART helper; stdin/stdout binary RPC, no shell commands. */
#define _DEFAULT_SOURCE
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <poll.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <dirent.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <signal.h>
#ifndef N12_TEST_TTY
#define N12_TTY "/dev/ttyS2"
#else
#define N12_TTY N12_TEST_TTY
#endif
static volatile sig_atomic_t stopped;
static void stop(int sig){(void)sig;stopped=1;}
static int all(int fd,void *p,size_t n,int wr){unsigned char *b=p;while(n&&!stopped){ssize_t k=wr?write(fd,b,n):read(fd,b,n);if(k<0&&errno==EINTR)continue;if(k<=0)return -1;b+=k;n-=k;}return n?-1:0;}
static int uart_write(int fd,unsigned char *b,size_t n){
 while(n&&!stopped){
  struct pollfd p={fd,POLLOUT,0};int r=poll(&p,1,100);
  if(r<0&&errno==EINTR)continue;
  if(r<0||p.revents&(POLLERR|POLLHUP|POLLNVAL))return -1;
  if(!r)continue;
  ssize_t k=write(fd,b,n);
  if(k<0&&(errno==EAGAIN||errno==EINTR))continue;
  if(k<=0)return -1;
  b+=k;n-=k;
 }
 return n||stopped?-1:tcdrain(fd);
}
static int reply(int status,const void *p,unsigned n){unsigned char h[]={status,n>>8,n};return all(1,h,3,1)||all(1,(void*)p,n,1);}
static int fail(const char *s){return reply(1,s,strlen(s));}
#ifndef N12_TEST_TTY
static int busy(void){
 DIR *d=opendir("/proc");if(!d)return 1;struct dirent *e;int found=0;
 while(!found&&(e=readdir(d))){char *end;long pid=strtol(e->d_name,&end,10);if(*end||pid<=0||pid==getpid())continue;
 char path[128];snprintf(path,sizeof path,"/proc/%ld/fd",pid);DIR *f=opendir(path);if(!f){if(errno==EACCES||errno==EPERM)found=1;continue;}struct dirent *x;
 while((x=readdir(f))){char *tail;strtol(x->d_name,&tail,10);if(*tail)continue;char link[192],target[256];snprintf(link,sizeof link,"%s/%.32s",path,x->d_name);ssize_t n=readlink(link,target,sizeof target-1);if(n>0){target[n]=0;if(!strcmp(target,N12_TTY)){found=1;break;}}}closedir(f);
 }closedir(d);return found;
}
#endif
int main(void){
 signal(SIGPIPE,SIG_IGN);struct sigaction sa={0};sa.sa_handler=stop;sigemptyset(&sa.sa_mask);sigaction(SIGTERM,&sa,NULL);sigaction(SIGINT,&sa,NULL);sigaction(SIGALRM,&sa,NULL);int fd=-1,saved=0,rc=1;struct termios old;unsigned char h[3],b[4096];
 #ifndef N12_TEST_TTY
 if(geteuid()!=0){fail("Root required");return 1;}
#endif
 #ifndef N12_TEST_TTY
 if(busy()){fail("UART busy or inaccessible");return 1;}
#endif
 fd=open(N12_TTY,O_RDWR|O_NOCTTY|O_NONBLOCK);if(fd<0){fail("UART open failed");return 1;}
 if(ioctl(fd,TIOCEXCL)<0){fail("UART exclusive access failed");close(fd);return 1;}
 if(
#ifndef N12_TEST_TTY
 busy()||
#endif
 tcgetattr(fd,&old)<0){fail("UART exclusive access failed");goto done;}saved=1;rc=0;
 while(!stopped){alarm(10);if(all(0,h,3,0))break;
 unsigned n=(h[1]<<8)|h[2];if(n>sizeof b||all(0,b,n,0))break;
 if(h[0]==4&&n==0){if(reply(0,b,0))break;
 }else if(h[0]==1&&n==2){unsigned rate=(b[0]<<8)|b[1];if(rate!=19200&&rate!=38400){fail("Invalid baud");break;}
 struct termios t=old;cfmakeraw(&t);t.c_cflag=CS8|CREAD|CLOCAL;t.c_cc[VMIN]=0;t.c_cc[VTIME]=0;speed_t speed=rate==19200?B19200:B38400;
 if(cfsetispeed(&t,speed)||cfsetospeed(&t,speed)||tcsetattr(fd,TCSANOW,&t)||tcflush(fd,TCIFLUSH)){fail("UART configure failed");break;}if(reply(0,b,0))break;
 }else if(h[0]==2&&n>0){if(uart_write(fd,b,n)){fail("UART write failed");break;}if(reply(0,b,0))break;
 }else if(h[0]==3&&n==0){struct pollfd p={fd,POLLIN,0};int r=poll(&p,1,50);if(r<0||p.revents&(POLLERR|POLLHUP|POLLNVAL)){fail("UART poll failed");break;}ssize_t k=r?read(fd,b,sizeof b):0;if(k<0&&errno==EAGAIN)k=0;if(k<0){fail("UART read failed");break;}if(reply(0,b,k))break;
 }else{fail("Invalid RPC");break;}
 }
 done:alarm(0);if(saved&&tcsetattr(fd,TCSANOW,&old)<0)rc=1;if(ioctl(fd,TIOCNXCL)<0)rc=1;close(fd);return stopped?1:rc;
}

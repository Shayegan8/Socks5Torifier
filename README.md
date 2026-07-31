# Socks5 Toralizer
Simple toralizer written with socks5

# Installation
run make command, then it generates a shared object, you can put the shared object in /usr/lib or /usr/local/lib its all your choice

# Usage
```
LD_PRELOAD=./libtoralize.so curl --http1.1 -v https://www.google.com
``` 
or
```
LD_PRELOAD=./libtoralize.so curl --no-alpn -v https://telegram.org
```

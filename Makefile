compile:
	gcc tory.c -o libtoralize.so -fPIC -shared -ldl -D_GNU_SOURCE

.PHONY: all clean chat-server chat-client

all: chat-server chat-client

chat-server:
	$(MAKE) -C chat-server

chat-client:
	$(MAKE) -C chat-client

clean:
	$(MAKE) -C chat-server clean
	$(MAKE) -C chat-client clean
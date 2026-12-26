CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -O2

.PHONY: test
test:
	$(CXX) $(CXXFLAGS) -Icomponents/twc_site tests/test_site_controller_protocol.cpp -o /tmp/twc-site-protocol-test
	/tmp/twc-site-protocol-test
	rm -f /tmp/twc-site-protocol-test

#include <iostream>

extern void test_portfolio_all();
extern void test_repository_all();
extern void test_integration_all();
extern void test_prices_all();

int main() {
  test_portfolio_all();
  test_repository_all();
  test_integration_all();
  test_prices_all();
  std::cout << "\nAll tests PASSED\n";
  return 0;
}

#pragma once

#include "prices/price_provider.hpp"
#include <functional>
#include <optional>
#include <string>

namespace prices {

// Parses Yahoo Finance chart endpoint JSON and extracts regularMarketPrice.
std::optional<int64_t> extract_price_from_json(const std::string& json_text);

// Defines the Yahoo price provider class.
class YahooPriceProvider final : public PriceProvider {
public:
  using FetchFn = std::function<std::optional<std::string>(const std::string& url)>;

  YahooPriceProvider();
  explicit YahooPriceProvider(FetchFn fetch_fn);

  std::unordered_map<std::string, PriceQuote> get_quotes(const std::vector<std::string>& ticker_list) override;

private:
  FetchFn fetch_fn_;
};

}  // namespace prices


#include "prices/yahoo_price_provider.hpp"

#include <cmath>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <sstream>

namespace prices {
namespace {

// Callback function to parse the data from the URL call.
size_t parse_data(void* contents, size_t size, size_t count, void* destination) {
  size_t total_bytes = size * count;
  auto* target_string = static_cast<std::string*>(destination);
  target_string->append(static_cast<const char*>(contents), total_bytes);
  return total_bytes;
}

// Calls the URL and returns the response body.
std::optional<std::string> make_http_request(const std::string& url) {
  CURL* curl_call = curl_easy_init();
  if (!curl_call) {
    return std::nullopt;
  }
  // Sets up the curl call.
  std::string response_body;
  curl_easy_setopt(curl_call, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl_call, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(curl_call, CURLOPT_WRITEFUNCTION, parse_data);
  curl_easy_setopt(curl_call, CURLOPT_WRITEDATA, &response_body);
  curl_easy_setopt(curl_call, CURLOPT_USERAGENT, "portfolio-rebalancer/1.0");

  // Performs the curl call.
  CURLcode result_code = curl_easy_perform(curl_call);
  long http_response_code = 0;
  curl_easy_getinfo(curl_call, CURLINFO_RESPONSE_CODE, &http_response_code);
  curl_easy_cleanup(curl_call);

  if (result_code != CURLE_OK || http_response_code != 200) {
    return std::nullopt;
  }
  return response_body;
}

// Scales input rounds to the nearest USD.
int64_t scale_to_usd(long double raw_num) {
  long double scaled_num = raw_num * static_cast<long double>(kScaledUSD);
  long double rounded_num = (scaled_num >= 0.0L) ? std::floor(scaled_num + 0.5L) : std::ceil(scaled_num - 0.5L);
  return static_cast<int64_t>(rounded_num);
}

}  // namespace

// Parses the Yahoo Finance chart endpoint JSON and extracts the regularMarketPrice.
std::optional<int64_t> extract_price_from_json(const std::string& json_text) {
  try {
    const auto json_data = nlohmann::json::parse(json_text);
    // Extracts the metadata from the JSON data.
    const auto& metadata = json_data.at("chart").at("result").at(0).at("meta");
    if (!metadata.contains("regularMarketPrice")) {
      return std::nullopt;
    }
    // Extracts price from the metadata.
    long double price = metadata.at("regularMarketPrice").get<long double>();
    return scale_to_usd(price);
  } catch (...) {
    return std::nullopt;
  }
}

// Defines the Yahoo price provider class.
YahooPriceProvider::YahooPriceProvider() : fetch_fn_(make_http_request) {}
YahooPriceProvider::YahooPriceProvider(FetchFn fetch_fn) : fetch_fn_(std::move(fetch_fn)) {}

// Returns a map of ticker to price quote for the given tickers.
std::unordered_map<std::string, PriceQuote> YahooPriceProvider::get_quotes(const std::vector<std::string>& ticker_list) {
  std::unordered_map<std::string, PriceQuote> quotes_map;
  for (const auto& ticker : ticker_list) {
    std::ostringstream request_url;
    request_url << "https://query1.finance.yahoo.com/v8/finance/chart/" << ticker;
    auto response_body = fetch_fn_(request_url.str());
    if (!response_body.has_value()) {
      continue;
    }
    auto price = extract_price_from_json(*response_body);
    if (!price.has_value()) {
      continue;
    }
    quotes_map.emplace(ticker, PriceQuote{*price});
  }
  return quotes_map;
}
}  // namespace prices

# portfolio-rebalancer

An engine that optimizes portfolio rebalancing using a multi-factor scoring model that balances competing constraints for maximal efficiency.

## Feature 1: Foundation

Build system, DB schema, load portfolio from SQLite.

### Build

```bash
# Prerequisites: cmake, sqlite3, pkg-config
brew install cmake sqlite pkg-config

mkdir build && cd build
cmake ..
make
```

### Run

```bash
# Create sample DB (optional)
sqlite3 portfolio.db < scripts/sample_db.sql

# Print portfolio summary
./rebalance --db portfolio.db
```

### Run Tests

```bash
cd build && make test
# or: ./test_runner
```

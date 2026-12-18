# Lens: data modelling and quality

Check: grain and keys of each table; normalisation versus query needs; slowly changing dimensions; schema evolution; nulls, duplicates and late data; data quality checks and where they run; lineage.
Evidence: the schema (path:line), sample row counts, the queries it must serve.
Traps: mixed grain in one table; surrogate keys without a business key; quality checks with no owner.

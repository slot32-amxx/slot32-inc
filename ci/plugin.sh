# What is special about this repository. All the other files in ci/ come from the standards and are the same everywhere.

# The tests create bots, ReAPI is not needed
MODULES="fakemeta"

# tests/ad_old.sma is built with it: plugins with different versions of the include work on one server
EXTRA_PACKAGES=("slot32_1_0 https://github.com/slot32-amxx/slot32-inc/releases/download/v1.0.0/slot32-1.0.0.zip 72aa29a0bae590071b7340463357aa5c988b997a4ff121eae2f395c4231e878c")
# Trial line

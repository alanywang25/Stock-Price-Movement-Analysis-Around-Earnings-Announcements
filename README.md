# Stock Price Movement Analysis Around Earnings Announcements

Note: The contents of this repository were imported from a separate repository. This project was the final project for FRE-GY 6883 (Financial Computing), which I took during the Spring 2026 semester at NYU Tandon.

**Project Summary**: This project implements an application analyze the impact of Q3 2025 earnings announcements on Russell 3000 stocks. By categorizing stocks into "Beat," "Meet," and "Miss" groups using a sector-neutral strategy based on earnings surprise within individual industry sectors, the system mitigates sector bias and utilizes bootstrapping (40 iterations of 30-stock samples) to ensure statistical robustness. The implemented C++ application integrates `libcurl` for real-time data retrieval via the EODHD API, uses STL maps and matrix structures for data management, and leverages gnuplot to visualize the Cumulative Average Abnormal Return (CAAR) and Average Abnormal Return (AAR) for each group. Users can interact with a multi-option menu to perform deep-dives into individual stock performance, view group-level statistical significance tables (t-stats and 95% confidence intervals), and generate comprehensive sector summary reports.

The project presentation can be found here: https://docs.google.com/presentation/d/1vp5FLMf3yllTH7BjxMzeZSq6XPt8hgZPV2gKyBSmAb4/edit?usp=sharing

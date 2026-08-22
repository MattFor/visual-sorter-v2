#!/usr/bin/env python3

#
# Created by MattFor on 01.04.2025.
#

import os
import sys

import pandas as pd
import matplotlib

if not os.environ.get("DISPLAY") and sys.platform.startswith("linux"):
	matplotlib.use("Agg")

import matplotlib.pyplot as plt

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
RESULTS_DIR = os.path.join(SCRIPT_DIR, "results")

multi_csv = os.path.join(RESULTS_DIR, "performance_results_multi.txt")
default_csv = os.path.join(RESULTS_DIR, "performance_results.txt")


def ask(prompt: str, default: str = "n") -> str:
	if not sys.stdin or not sys.stdin.isatty():
		return default

	try:
		return input(prompt)
	except EOFError:
		return default


if len(sys.argv) > 1:
	csv_file = sys.argv[1]
elif os.path.exists(multi_csv) and os.path.exists(default_csv):
	answer = ask("Multi-size results file detected. Would you like to use it for plotting? (y/n): ")
	csv_file = multi_csv if answer.lower().startswith("y") else default_csv
elif os.path.exists(multi_csv):
	csv_file = multi_csv
else:
	csv_file = default_csv

if not os.path.exists(csv_file):
	print(f"No results file at {csv_file}. Run the visualiser in performance measurement mode first.")
	sys.exit(1)

# Read the CSV into a DataFrame
try:
	df = pd.read_csv(csv_file)
except Exception as e:
	print(f"Error reading {csv_file}: {e}")
	sys.exit(1)

required_columns = {"Algorithm", "TestType", "ArraySize", "Duration_ms"}
missing = required_columns - set(df.columns)
if missing:
	print(f"{csv_file} is missing the column(s): {', '.join(sorted(missing))}")
	sys.exit(1)

desired_tests = ["Mixed", "All Negative", "All Positive", "Already Sorted", "Reverse Sorted"]
df = df[df["TestType"].isin(desired_tests)]
if df.empty:
	print("No data found for the desired test types. Exiting.")
	sys.exit(1)

df["ArraySize"] = pd.to_numeric(df["ArraySize"], errors="coerce")
df["Duration_ms"] = pd.to_numeric(df["Duration_ms"], errors="coerce")
df = df.dropna(subset=["ArraySize", "Duration_ms"])

group1 = [
	"Bubble Sort",
	"Insertion Sort",
	"Selection Sort",
	"Cocktail Sort",
	"Gnome Sort"
]

group2 = [
	"Quicksort",
	"Shell Sort",
	"Heap Sort",
	"Radix LSD Bucket Sort",
	"Timsort",
	"Spreadsort"
]

combined = group1 + group2

output_dir = os.path.join(RESULTS_DIR, "plots")

multi_mode = len(df["ArraySize"].unique()) > 1
sub_dir = os.path.join(output_dir, "multi" if multi_mode else "single")

os.makedirs(sub_dir, exist_ok=True)

total_graphs = len(desired_tests) * 3
graph_counter = 0
written_files = []


def palette(count: int):
	source = matplotlib.colormaps["tab20"]
	return [source(i / 20.0) for i in range(count)]


# noinspection shadowing-names
def plot_line(df_group, title, output_filename):
	plt.figure(figsize=(16, 9))  # Wider figure.

	algs = sorted(df_group["Algorithm"].unique())
	for alg, colour in zip(algs, palette(len(algs))):
		df_alg = df_group[df_group["Algorithm"] == alg].sort_values("ArraySize")
		plt.plot(df_alg["ArraySize"], df_alg["Duration_ms"], marker="o", label=alg, color=colour)

	plt.xlabel("Array Size", fontsize=14)
	plt.ylabel("Duration (ms)", fontsize=14)
	plt.title(title, fontsize=16)
	plt.legend(loc="best", fontsize=12)
	plt.grid(True)
	plt.tight_layout()

	path = os.path.join(sub_dir, output_filename)
	plt.savefig(path)
	plt.close()
	written_files.append(path)


# Function for bar plots (used in single-size mode)
# noinspection shadowing-names
def plot_bar(df_group, title, output_filename):
	plt.figure(figsize=(14, 8))

	# For each algorithm, get the average duration
	algs = sorted(df_group["Algorithm"].unique())
	durations = [df_group[df_group["Algorithm"] == alg]["Duration_ms"].mean() for alg in algs]

	plt.bar(range(len(algs)), durations, tick_label=algs, color=palette(len(algs)))
	plt.xlabel("Algorithm", fontsize=14)
	plt.xticks(rotation=45, ha="right")
	plt.ylabel("Duration (ms)", fontsize=14)
	plt.title(title, fontsize=16)
	plt.grid(True, axis="y")
	plt.tight_layout()

	path = os.path.join(sub_dir, output_filename)
	plt.savefig(path)
	plt.close()
	written_files.append(path)


# noinspection shadowing-names
def draw(df_group, title, filename):
	if df_group.empty:
		print(f"No data for '{title}'. Skipping.")
		return

	if multi_mode:
		plot_line(df_group, title, filename)
	else:
		plot_bar(df_group, title, filename)


# Loop through each test type.
for test_type in desired_tests:
	df_test = df[df["TestType"] == test_type]
	if df_test.empty:
		print(f"No data for test type '{test_type}' found. Skipping.")
		continue

	suffix = "_line" if multi_mode else ""

	for label, algorithms, tag in (
			("Basic Methods (Group I)", group1, "group1"),
			("Advanced Methods (Group II)", group2, "group2"),
			("Combined Basic and Advanced Methods", combined, "combined"),
	):
		graph_counter += 1
		title = f"{test_type} Data: {label}"
		print(f"Generating graph {graph_counter} of {total_graphs}: {title}")
		draw(df_test[df_test["Algorithm"].isin(algorithms)], title, f"{test_type}_{tag}{suffix}.png")

print("Plotting complete. Plots saved to:", sub_dir)
print(f"{len(written_files)} graphs were generated out of a total of {total_graphs} expected.")

answer = ask("Would you like to display the graphs now? (y/n): ")
if answer.lower().startswith("y"):
	for filepath in written_files:
		if sys.platform.startswith("win"):
			os.startfile(filepath)
		elif sys.platform.startswith("darwin"):  # MacOS
			os.system(f"open \"{filepath}\"")
		elif sys.platform.startswith("linux"):
			os.system(f"xdg-open \"{filepath}\"")
		else:
			print(f"Please open the file manually: {filepath}")
else:
	print("Graphs will not be displayed.")

ask("Press Enter to close graphing program...", "")

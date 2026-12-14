# -*- coding: utf-8 -*-
"""Вариант 6, Ту-154: тёмный лист, коричневый и зелёный, треугольники."""

import os
import csv

import matplotlib.pyplot as plt

DIR = os.path.dirname(os.path.abspath(__file__))


def nastroit():
	plt.style.use("default")
	plt.rcParams["font.size"] = 11


def read_rows(name):
	path = os.path.join(DIR, name)
	with open(path, newline="", encoding="utf-8") as handle:
		rows = list(csv.DictReader(handle))
	cols = {}
	for key in rows[0]:
		try:
			cols[key] = [float(row[key]) for row in rows]
		except ValueError:
			cols[key] = [row[key] for row in rows]
	return cols


def kolonki(data, key):
	if key == "vh":
		return data["velocity_kmh"], data["altitude_m"]
	if key == "alpha":
		return data["time_s"], data["alpha_deg"]
	if key == "altitude":
		return [z / 1000.0 for z in data["distance_m"]], data["altitude_m"]
	return [z / 1000.0 for z in data["distance_m"]], data["fuel_kg"]


SPECS = [
	{
		"key": "vh",
		"file": "variant6_vh.png",
		"title": "Зависимость высоты от скорости",
		"xlabel": "скорость, км/ч",
		"ylabel": "высота полёта, м",
	},
	{
		"key": "alpha",
		"file": "variant6_alpha.png",
		"title": "Изменение угла атаки",
		"xlabel": "время полёта, с",
		"ylabel": "угол атаки, град",
	},
	{
		"key": "altitude",
		"file": "variant6_altitude.png",
		"title": "Высота вдоль маршрута",
		"xlabel": "пройденный путь, км",
		"ylabel": "высота полёта, м",
	},
	{
		"key": "fuel",
		"file": "variant6_fuel.png",
		"title": "Топливо вдоль маршрута",
		"xlabel": "пройденный путь, км",
		"ylabel": "израсходовано топлива, кг",
	},
]


def paint(ax, series, spec):
	for data, label, color in series:
		x, y = kolonki(data, spec["key"])
		ax.plot(x, y, "o-", color=color, label=label)
	ax.set_xlabel(spec["xlabel"])
	ax.set_ylabel(spec["ylabel"])
	ax.set_title(spec["title"])
	ax.grid(True)
	ax.legend()

def dump_one(series, spec):
	fig, ax = plt.subplots(figsize=(7, 5))
	paint(ax, series, spec)
	fig.tight_layout()
	out = os.path.join(DIR, spec["file"])
	fig.savefig(out, dpi=150)
	plt.close(fig)
	print("[fig]", out)


def flowchart():
	from matplotlib.patches import FancyArrowPatch, FancyBboxPatch

	labels = [
		"Исходные данные варианта 6",
		"Сетка по V и H",
		"Элементарный участок:\nразгон, подъём или подъём-разгон",
		"Балансировка угла атаки,\nвремя и расход топлива участка",
		"Уравнение Беллмана\nот конечной точки к начальной",
		"Восстановление траектории",
		"Таблица и графики\nдля обоих критериев",
	]
	fig, ax = plt.subplots(figsize=(8, 11))
	ax.set_facecolor("white")
	ax.set_xlim(0, 10)
	ax.set_ylim(0, len(labels) + 1)
	ax.axis("off")
	ax.set_title("Схема программы, Ту-154", fontsize=14)
	for i, text in enumerate(labels):
		y = len(labels) - i
		box = FancyBboxPatch(
			(1.2, y - 0.38), 7.6, 0.76,
			boxstyle="square,pad=0.02",
			linewidth=1.4, edgecolor="#0d47a1", facecolor="#e3f2fd",
		)
		ax.add_patch(box)
		ax.text(5, y, text, ha="center", va="center", fontsize=11)
		if i + 1 < len(labels):
			ax.add_patch(FancyArrowPatch(
				(5, y - 0.38), (5, y - 0.62),
				arrowstyle="-|>", mutation_scale=14, color="#0d47a1", linewidth=1.4,
			))
	fig.tight_layout()
	out = os.path.join(DIR, "variant6_flowchart.png")
	fig.savefig(out, dpi=150)
	plt.close(fig)
	print("[fig]", out)


def table_html(data):
	modes = data["mode"]
	rows = []
	header = ("режим", "H, м", "V, км/ч", "t, с",
				"топливо, кг", "α, град", "Θ, град", "дальность, м")
	rows.append("<tr>" + "".join("<th>%s</th>" % h for h in header) + "</tr>")
	names = {
		"start": "старт",
		"accel": "разгон",
		"climb": "подъём",
		"climb-accel": "подъём-разгон",
	}
	for i in range(len(modes)):
		cells = [
			names.get(modes[i], modes[i]),
			"%.2f" % data["altitude_m"][i],
			"%.2f" % data["velocity_kmh"][i],
			"%.2f" % data["time_s"][i],
			"%.2f" % data["fuel_kg"][i],
			"%.2f" % data["alpha_deg"][i],
			"%.2f" % data["theta_deg"][i],
			"%.2f" % data["distance_m"][i],
		]
		rows.append("<tr>" + "".join("<td>%s</td>" % c for c in cells) + "</tr>")
	return "<table>\n" + "\n".join(rows) + "\n</table>"


def report(fuel, time):
	src = os.path.join(DIR, "variant6_report_src.html")
	if not os.path.isfile(src):
		return
	raw = open(src, "rb").read()
	try:
		text = raw.decode("utf-8-sig")
	except UnicodeDecodeError:
		text = raw.decode("cp1251")
	listing = open(os.path.join(DIR, "variant6.cpp"), "r", encoding="utf-8", errors="replace").read()
	listing = listing.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
	text = text.replace("__TABLE_FUEL__", table_html(fuel))
	text = text.replace("__TABLE_TIME__", table_html(time))
	text = text.replace("__LISTING__", listing)
	out = os.path.join(DIR, "variant6_report.html")
	open(out, "w", encoding="utf-8").write(text)
	print("[fig] отчёт", out)


def run():
	nastroit()
	fuel = read_rows("variant6_min_fuel.csv")
	time = read_rows("variant6_min_time.csv")
	series = (
		(fuel, "минимум топлива", "#3db7e8"),
		(time, "минимум времени", "#111111"),
	)
	# на общем листе: высота | топливо / скорость-высота | угол атаки
	na_liste = ("altitude", "fuel", "vh", "alpha")
	po_klyuchu = {item["key"]: item for item in SPECS}

	fig, axes = plt.subplots(2, 2, figsize=(11, 8))
	for ax, key in zip(axes.flat, na_liste):
		paint(ax, series, po_klyuchu[key])
	fig.suptitle("Ту-154, вариант 6")
	fig.tight_layout()
	out = os.path.join(DIR, "variant6_plots.png")
	fig.savefig(out, dpi=150)
	plt.close(fig)
	print("[fig]", out)

	for spec in SPECS:
		dump_one(series, spec)

	flowchart()
	report(fuel, time)


if __name__ == "__main__":
	run()

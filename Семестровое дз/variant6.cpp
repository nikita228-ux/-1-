/*
============================================================
Вариант 6. Ту-154.
Набор: 400 м, 320 км/ч -> 6500 м, 900 км/ч.
Сетка по скорости и высоте, динамическое программирование.
Два критерия: минимум топлива и минимум времени.
Тяга не выше 90% номинала. Cp = 0.72 кг/(кгс*ч),
снято с графика на 11 км и дальше держится постоянным.
Три двигателя НК-8-2.
============================================================
*/

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>

using std::asin;
using std::cos;
using std::cout;
using std::endl;
using std::fabs;
using std::fixed;
using std::left;
using std::log;
using std::ofstream;
using std::right;
using std::setprecision;
using std::setw;
using std::sin;
using std::string;
using std::system;
using std::vector;

const double g_tyazh = 9.81;
const double pi_const = 3.141592653589793;
const double m_samoleta = 98000.0;
const double s_kryla = 201.0;
const double cx_0 = 0.020;
const double k_max = 15.5;
const double a_pol = 1.0 / (4.0 * k_max * k_max * cx_0);
const double cy_0 = 0.20;
const double cy_grad = 0.085;
const double cy_max = 1.50;
const double alpha_ot = -2.0 * pi_const / 180.0;
const double alpha_do = 16.0 * pi_const / 180.0;
const double dolya_r = 0.90;
const double c_p = 0.72;
const double fi_dv = 0.0;
const double h_0 = 400.0;
const double h_k = 6500.0;
const double v_0_kmh = 320.0;
const double v_k_kmh = 900.0;
const int n_v = 8;
const int n_h = 13;
const double INFTY = 1.0e300;

/* ---------- стандартная атмосфера ---------- */

class Gost4401 {
public:
	Gost4401();
	double plotnost(double h) const;
	double skor_zvuka(double h) const;

private:
	double interp(double h, const vector<double>& xs, const vector<double>& ys) const;
	vector<double> h_tab;
	vector<double> rho_tab;
	vector<double> a_tab;
};

Gost4401::Gost4401() {
	h_tab = {0, 500, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000};
	rho_tab = {1.22500, 1.16727, 1.11166, 1.00655, 0.909254, 0.819347, 0.736429,
				0.660111, 0.590018, 0.526783, 0.467063, 0.413510};
	a_tab = {340.294, 338.37, 336.435, 332.532, 328.584, 324.589, 320.545,
				316.452, 312.306, 308.105, 303.848, 299.532};
}

double Gost4401::plotnost(double h) const {
	return interp(h, h_tab, rho_tab);
}

double Gost4401::skor_zvuka(double h) const {
	return interp(h, h_tab, a_tab);
}

double Gost4401::interp(double h, const vector<double>& xs, const vector<double>& ys) const {
	if (xs.empty()) return 0;
	if (h <= xs[0]) return ys[0];
	if (h >= xs[xs.size() - 1]) return ys[ys.size() - 1];
	for (int i = 0; i + 1 < (int)xs.size(); i++) {
		if (h >= xs[i] && h <= xs[i + 1]) {
			double dolya = (h - xs[i]) / (xs[i + 1] - xs[i]); // доля отрезка
			return ys[i] + dolya * (ys[i + 1] - ys[i]);
		}
	}
	return ys[ys.size() - 1];
}

/* ---------- три НК-8-2 ---------- */

class TriNk8 {
public:
	double nominal_kgs(double H, double M) const;
	double tyaga_kgs(double H, double M) const;
};

double TriNk8::nominal_kgs(double H, double M) const {
	double hkm = H / 1000.0; // высота в км
	if (hkm < 0.0) hkm = 0.0;
	if (hkm > 11.0) hkm = 11.0; // график тяги кончается на 11 км
	if (M < 0.0) M = 0.0;
	double po_vysote = 1.0 - 0.55 * hkm / 11.0;
	double po_chislu_m = 1.0 - 0.10 * M;
	if (po_chislu_m < 0.70) po_chislu_m = 0.70;
	return 3.0 * 9500.0 * po_vysote * po_chislu_m; // три двигателя
}

double TriNk8::tyaga_kgs(double H, double M) const {
	return dolya_r * nominal_kgs(H, M); // не выше 90%
}

/* ---------- поляра убранной механизации ---------- */

class ChistayaPolyara {
public:
	explicit ChistayaPolyara(double area);
	double cy_alpha(double alpha) const;
	double cx_cy(double cy) const;
	double s_ref;
};

ChistayaPolyara::ChistayaPolyara(double area) : s_ref(area) {}

double ChistayaPolyara::cy_alpha(double alpha) const {
	return cy_0 + cy_grad * (alpha * 180.0 / pi_const);
}

double ChistayaPolyara::cx_cy(double cy) const {
	return cx_0 + a_pol * cy * cy;
}

struct Sily {
	bool ok;
	double alpha;
	double sx;
	double sy;
	double cy;
	double cx;
	double p_kgs;
	double mera;
};

struct Uchastok {
	bool ok;
	double time;
	double fuel;
	double distance;
	double alpha;
	double theta;
	double cy;
	double cx;
	double p_kgs;
};

struct Uzel {
	string rezhim;
	double t;
	double h;
	double v;
	double put;
	double fuel;
	double alpha;
	double theta;
	double thrust;
};

class Tu154 {
public:
	Tu154();
	TriNk8 dvig;
	ChistayaPolyara polyara;
	double m;
};

Tu154::Tu154() : polyara(s_kryla), m(m_samoleta) {}

/* ---------- журнал траектории ---------- */

class Trassa {
public:
	void dobavit(const string& rezhim, double t, double h, double v,
					double put, double fuel, double alpha, double theta, double thrust);
	double vremya_itog() const;
	double toplivo_itog() const;
	double dalnost_itog() const;
	bool zapis_csv(const string& imya) const;
	void pechat() const;

private:
	static string metka(const string& kod);
	vector<Uzel> uzly;
};

void Trassa::dobavit(const string& rezhim, double t, double h, double v,
						double put, double fuel, double alpha, double theta, double thrust) {
	Uzel u;
	u.rezhim = rezhim;
	u.t = t;
	u.h = h;
	u.v = v;
	u.put = put;
	u.fuel = fuel;
	u.alpha = alpha;
	u.theta = theta;
	u.thrust = thrust;
	uzly.push_back(u);
}

double Trassa::vremya_itog() const {
	if (uzly.empty()) return 0;
	return uzly[uzly.size() - 1].t;
}

double Trassa::toplivo_itog() const {
	if (uzly.empty()) return 0;
	return uzly[uzly.size() - 1].fuel;
}

double Trassa::dalnost_itog() const {
	if (uzly.empty()) return 0;
	return uzly[uzly.size() - 1].put;
}

bool Trassa::zapis_csv(const string& imya) const {
	ofstream fout(imya);
	if (!fout.is_open()) return false;
	fout << setprecision(12);
	fout << "time_s,altitude_m,velocity_ms,velocity_kmh,distance_m,fuel_kg,alpha_deg,theta_deg,thrust_kgf,mode" << endl;
	for (int i = 0; i < (int)uzly.size(); i++) {
		fout << uzly[i].t << ","
				<< uzly[i].h << ","
				<< uzly[i].v << ","
				<< uzly[i].v * 3.6 << ","
				<< uzly[i].put << ","
				<< uzly[i].fuel << ","
				<< uzly[i].alpha * 180.0 / pi_const << ","
				<< uzly[i].theta * 180.0 / pi_const << ","
				<< uzly[i].thrust << ","
				<< uzly[i].rezhim << endl;
	}
	return fout.good();
}

string Trassa::metka(const string& kod) {
	if (kod == "start") return "старт";
	if (kod == "accel") return "разгон";
	if (kod == "climb") return "подъем";
	if (kod == "climb-accel") return "разгон-набор";
	return kod;
}

void Trassa::pechat() const {
	cout << fixed << setprecision(2);
	for (int i = 0; i < (int)uzly.size(); i++) {
		cout << "[Tu-154] " << metka(uzly[i].rezhim)
				<< "  H=" << uzly[i].h
				<< "  V=" << uzly[i].v * 3.6
				<< "  t=" << uzly[i].t
				<< "  G=" << uzly[i].fuel
				<< "  a=" << uzly[i].alpha * 180.0 / pi_const
				<< "  th=" << uzly[i].theta * 180.0 / pi_const
				<< "  P=" << uzly[i].thrust << endl;
	}
}

/* ---------- баланс сил на участке ---------- */
/* tip: 0 разгон, 1 набор, 2 набор с разгоном */

Sily podbor_alpha(const Tu154& board, const Gost4401& air, int tip,
					double rho, double v, double h, double K) {
	Sily luchsh;
	luchsh.ok = false;
	luchsh.mera = INFTY;
	luchsh.alpha = 0;
	luchsh.sx = 0;
	luchsh.sy = 0;
	luchsh.cy = 0;
	luchsh.cx = 0;
	luchsh.p_kgs = 0;

	double M = v / air.skor_zvuka(h);
	double p_kgs = board.dvig.tyaga_kgs(h, M);
	double T = p_kgs * g_tyazh; // тяга, Н
	double N = board.m * g_tyazh; // вес, Н
	double s = board.polyara.s_ref;
	int n_prob = 401;

	/* --- грубая сетка по углу атаки --- */
	for (int i = 0; i < n_prob; i++) {
		double alpha = alpha_ot + (alpha_do - alpha_ot) * i / (n_prob - 1);
		double cy = board.polyara.cy_alpha(alpha);
		if (cy > cy_max || cy < -cy_max) continue;
		double cx = board.polyara.cx_cy(cy);
		double L = 0.5 * rho * v * v * s * cy;
		double D = 0.5 * rho * v * v * s * cx;
		double sx = T * cos(alpha + fi_dv) - D;
		double sy = T * sin(alpha + fi_dv) + L;
		double mera = 0;
		bool prinyat = false;
		if (tip == 0) {
			if (sx > 0.0) {
				mera = fabs(sy - N); // подъёмная сила против веса
				prinyat = true;
			}
		} else if (tip == 1) {
			if (sx > 0.0 && sy > 0.0 && sx <= N) {
				mera = fabs(sx * sx + sy * sy - N * N) / (N * N);
				prinyat = true;
			}
		} else {
			double denom = board.m * (v / K + g_tyazh);
			double sn = sx / denom;
			double cs = sy / N;
			if (sn > 0.0 && cs > 0.0 && sn < 1.0) {
				mera = fabs(sn * sn + cs * cs - 1.0);
				prinyat = true;
			}
		}
		if (prinyat && mera < luchsh.mera) {
			luchsh.ok = true;
			luchsh.mera = mera;
			luchsh.alpha = alpha;
			luchsh.sx = sx;
			luchsh.sy = sy;
			luchsh.cy = cy;
			luchsh.cx = cx;
			luchsh.p_kgs = p_kgs;
		}
	}

	if (!luchsh.ok) return luchsh;

	/* --- сужение шага вокруг найденного угла --- */
	double shag = (alpha_do - alpha_ot) / (n_prob - 1);
	for (int krug = 0; krug < 12; krug++) {
		shag = shag * 0.5;
		double opory[3];
		opory[0] = luchsh.alpha - shag;
		opory[1] = luchsh.alpha;
		opory[2] = luchsh.alpha + shag;
		Sily blizko;
		blizko.ok = false;
		blizko.mera = INFTY;
		for (int k = 0; k < 3; k++) {
			double alpha = opory[k];
			if (alpha < alpha_ot || alpha > alpha_do) continue;
			double cy = board.polyara.cy_alpha(alpha);
			if (cy > cy_max || cy < -cy_max) continue;
			double cx = board.polyara.cx_cy(cy);
			double L = 0.5 * rho * v * v * s * cy;
			double D = 0.5 * rho * v * v * s * cx;
			double sx = T * cos(alpha + fi_dv) - D;
			double sy = T * sin(alpha + fi_dv) + L;
			double mera = 0;
			bool prinyat = false;
			if (tip == 0) {
				if (sx > 0.0) {
					mera = fabs(sy - N);
					prinyat = true;
				}
			} else if (tip == 1) {
				if (sx > 0.0 && sy > 0.0 && sx <= N) {
					mera = fabs(sx * sx + sy * sy - N * N) / (N * N);
					prinyat = true;
				}
			} else {
				double denom = board.m * (v / K + g_tyazh);
				double sn = sx / denom;
				double cs = sy / N;
				if (sn > 0.0 && cs > 0.0 && sn < 1.0) {
					mera = fabs(sn * sn + cs * cs - 1.0);
					prinyat = true;
				}
			}
			if (prinyat && mera < blizko.mera) {
				blizko.ok = true;
				blizko.mera = mera;
				blizko.alpha = alpha;
				blizko.sx = sx;
				blizko.sy = sy;
				blizko.cy = cy;
				blizko.cx = cx;
				blizko.p_kgs = p_kgs;
			}
		}
		if (!blizko.ok) break;
		luchsh = blizko;
	}

	if (tip == 0 && luchsh.mera > 5000.0) luchsh.ok = false;
	if (tip == 1 && luchsh.mera > 0.01) luchsh.ok = false;
	if (tip == 2 && luchsh.mera > 0.01) luchsh.ok = false;
	return luchsh;
}

/* ---------- кинематика ребра, отдельно от баланса ---------- */

void tochka_uchastka(int tip, double v1, double h1, double v2, double h2,
						double& v, double& h, double& K) {
	K = 1.0;
	if (tip == 0) { // разгон, высота постоянная
		v = 0.5 * (v1 + v2);
		h = h1;
		return;
	}
	if (tip == 1) { // набор без разгона
		v = v1;
		h = 0.5 * (h1 + h2);
		return;
	}
	v = 0.5 * (v1 + v2);
	h = 0.5 * (h1 + h2);
	K = (h2 - h1) / (v2 - v1); // dH/dV
}

bool dvizhenie(int tip, double v, double K, double m, double N, double sx, double sy,
				double v1, double v2, double h1, double h2,
				double& t, double& put, double& theta) {
	if (tip == 0) {
		double ax = sx / m;
		if (ax <= 1.0e-6) return false;
		t = (v2 - v1) / ax;
		put = (v2 * v2 - v1 * v1) / (2.0 * ax);
		theta = 0.0;
		return true;
	}
	if (tip == 1) {
		double sn = sx / N;
		double cs = sy / N;
		if (sn <= 1.0e-4 || sn >= 1.0) return false;
		theta = asin(sn);
		t = (h2 - h1) / (v * sn);
		put = (h2 - h1) * cs / sn;
		return true;
	}
	double denom = m * (v / K + g_tyazh);
	double sn = sx / denom;
	double cs = sy / N;
	if (sn <= 1.0e-4 || sn >= 1.0) return false;
	theta = asin(sn);
	t = (K / sn) * log(v2 / v1);
	put = (h2 - h1) * cs / sn;
	return true;
}

Uchastok cena_uchastka(const Tu154& board, const Gost4401& air, int tip,
						double v1, double h1, double v2, double h2) {
	Uchastok uch;
	uch.ok = false;
	uch.time = 0;
	uch.fuel = 0;
	uch.distance = 0;
	uch.alpha = 0;
	uch.theta = 0;
	uch.cy = 0;
	uch.cx = 0;
	uch.p_kgs = 0;

	double v = 0;
	double h = 0;
	double K = 1.0;
	tochka_uchastka(tip, v1, h1, v2, h2, v, h, K);

	double rho = air.plotnost(h);
	if (rho <= 0.0 || v <= 0.0 || air.skor_zvuka(h) <= 0.0) return uch;

	Sily sily = podbor_alpha(board, air, tip, rho, v, h, K);
	if (!sily.ok) return uch;

	double m = board.m;
	double N = m * g_tyazh;
	double t = 0;
	double put = 0;
	double theta = 0;
	if (!dvizhenie(tip, v, K, m, N, sily.sx, sily.sy, v1, v2, h1, h2, t, put, theta)) return uch;
	if (t <= 0.0 || put < 0.0) return uch; // участок должен идти вперёд

	uch.ok = true;
	uch.time = t;
	uch.distance = put;
	uch.theta = theta;
	uch.fuel = c_p * sily.p_kgs * t / 3600.0; // кг, Cp в кг/(кгс*ч)
	uch.alpha = sily.alpha;
	uch.cy = sily.cy;
	uch.cx = sily.cx;
	uch.p_kgs = sily.p_kgs;
	return uch;
}

bool vyzov_grafikov() {
	int kod = system("python plot_variant6.py");
	return kod == 0;
}

/* ---------- обратный ход Беллмана ---------- */
/* kriteriy: 1 — топливо, 0 — время */

bool obratnyi_hod(const Tu154& board, const Gost4401& air, int kriteriy,
					double v0, double vk, Trassa& trassa, int& skolko) {
	double dV = (vk - v0) / n_v;
	double dH = (h_k - h_0) / n_h;
	vector<vector<double>> stoim(n_v + 1, vector<double>(n_h + 1, INFTY));
	vector<vector<int>> vybor(n_v + 1, vector<int>(n_h + 1, -1));
	stoim[n_v][n_h] = 0.0;
	skolko = 0;

	for (int kv = n_v; kv >= 0; kv--) {
		for (int kh = n_h; kh >= 0; kh--) {
			if (kv == n_v && kh == n_h) continue;
			double v_uz = v0 + kv * dV;
			double h_uz = h_0 + kh * dH;
			int tipi[3];
			int i_sled[3];
			int j_sled[3];
			int n_vetv = 0;
			if (kv + 1 <= n_v) {
				tipi[n_vetv] = 0;
				i_sled[n_vetv] = kv + 1;
				j_sled[n_vetv] = kh;
				n_vetv++;
			}
			if (kh + 1 <= n_h) {
				tipi[n_vetv] = 1;
				i_sled[n_vetv] = kv;
				j_sled[n_vetv] = kh + 1;
				n_vetv++;
			}
			if (kv + 1 <= n_v && kh + 1 <= n_h) {
				tipi[n_vetv] = 2;
				i_sled[n_vetv] = kv + 1;
				j_sled[n_vetv] = kh + 1;
				n_vetv++;
			}
			for (int q = 0; q < n_vetv; q++) {
				double v_nov = v0 + i_sled[q] * dV;
				double h_nov = h_0 + j_sled[q] * dH;
				Uchastok uch = cena_uchastka(board, air, tipi[q], v_uz, h_uz, v_nov, h_nov);
				if (!uch.ok) continue;
				skolko++;
				double plata = uch.time;
				if (kriteriy == 1) plata = uch.fuel;
				if (stoim[i_sled[q]][j_sled[q]] >= INFTY / 2.0) continue;
				double dalshe = plata + stoim[i_sled[q]][j_sled[q]];
				if (dalshe < stoim[kv][kh]) {
					stoim[kv][kh] = dalshe;
					vybor[kv][kh] = tipi[q];
				}
			}
		}
	}

	if (stoim[0][0] >= INFTY / 2.0) return false;

	trassa.dobavit("start", 0.0, h_0, v0, 0.0, 0.0, 0.0, 0.0, 0.0);
	int kv = 0;
	int kh = 0;
	double t = 0.0;
	double fuel = 0.0;
	double put = 0.0;
	int schet = 0;
	while (!(kv == n_v && kh == n_h)) {
		schet++;
		if (schet > n_v + n_h + 2 || vybor[kv][kh] < 0) return false;
		int tip = vybor[kv][kh];
		int kv2 = kv;
		int kh2 = kh;
		string rezhim = "accel";
		if (tip == 0) {
			kv2 = kv + 1;
			rezhim = "accel";
		} else if (tip == 1) {
			kh2 = kh + 1;
			rezhim = "climb";
		} else {
			kv2 = kv + 1;
			kh2 = kh + 1;
			rezhim = "climb-accel";
		}
		double v_uz = v0 + kv * dV;
		double h_uz = h_0 + kh * dH;
		double v_nov = v0 + kv2 * dV;
		double h_nov = h_0 + kh2 * dH;
		Uchastok uch = cena_uchastka(board, air, tip, v_uz, h_uz, v_nov, h_nov);
		if (!uch.ok) return false;
		t = t + uch.time;
		fuel = fuel + uch.fuel;
		put = put + uch.distance;
		trassa.dobavit(rezhim, t, h_nov, v_nov, put, fuel, uch.alpha, uch.theta, uch.p_kgs);
		kv = kv2;
		kh = kh2;
	}

	double proverka = trassa.vremya_itog();
	if (kriteriy == 1) proverka = trassa.toplivo_itog();
	if (fabs(proverka - stoim[0][0]) > 1.0e-4) return false;
	return true;
}

int otkaz(bool ploho, const char* tekst) {
	if (!ploho) return 0;
	cout << "[Tu-154] " << tekst << endl;
	return 1;
}

int main() {
	double m = m_samoleta;
	double s = s_kryla;
	if (otkaz(m <= 0 || s <= 0, "масса или площадь крыла")) return 1;
	if (otkaz(h_0 <= 0 || h_k <= 0, "высота")) return 1;
	if (otkaz(v_0_kmh <= 0 || v_k_kmh <= 0, "скорость")) return 1;
	if (otkaz(h_k <= h_0 || v_k_kmh <= v_0_kmh, "конечная точка не дальше старта")) return 1;
	if (otkaz(n_v <= 0 || n_h <= 0, "шаги сетки")) return 1;
	if (otkaz(c_p < 0, "Cp")) return 1;
	if (otkaz(dolya_r <= 0, "доля тяги")) return 1;

	Gost4401 air;
	if (otkaz(air.plotnost(h_0) <= 0 || air.plotnost(h_k) <= 0 ||
				air.skor_zvuka(h_0) <= 0 || air.skor_zvuka(h_k) <= 0, "атмосфера")) return 1;

	Tu154 board;
	double v0 = v_0_kmh / 3.6;
	double vk = v_k_kmh / 3.6;
	Trassa po_toplivu;
	Trassa po_vremeni;
	int sk_fuel = 0;
	int sk_time = 0;

	if (!obratnyi_hod(board, air, 1, v0, vk, po_toplivu, sk_fuel)) {
		cout << "[Tu-154] путь не найден" << endl;
		return 1;
	}
	if (!obratnyi_hod(board, air, 0, v0, vk, po_vremeni, sk_time)) {
		cout << "[Tu-154] путь не найден" << endl;
		return 1;
	}

	cout << fixed << setprecision(2);
	cout << "[Tu-154] вариант 6" << endl;
	cout << "[Tu-154] самолёт Ту-154" << endl;
	cout << "[Tu-154] масса, кг: " << m << endl;
	cout << "[Tu-154] площадь крыла, м2: " << s << endl;
	cout << "[Tu-154] двигателей: 3" << endl;
	cout << "[Tu-154] ограничение тяги, %: " << dolya_r * 100.0 << endl;
	cout << "[Tu-154] Cp, кг/(кгс*ч): " << setprecision(3) << c_p << setprecision(2) << endl;
	cout << "[Tu-154] Cp с графика 11 км, дальше константа, топливо линейно по Cp" << endl;
	cout << "[Tu-154] старт, м: " << h_0 << endl;
	cout << "[Tu-154] старт, км/ч: " << v_0_kmh << endl;
	cout << "[Tu-154] финиш, м: " << h_k << endl;
	cout << "[Tu-154] финиш, км/ч: " << v_k_kmh << endl;
	cout << "[Tu-154] шагов V: " << n_v << endl;
	cout << "[Tu-154] шагов H: " << n_h << endl;
	cout << "[Tu-154] плотность на старте: " << setprecision(6) << air.plotnost(h_0) << setprecision(2) << endl;
	cout << endl;

	cout << "[Tu-154] минимум топлива" << endl;
	po_toplivu.pechat();
	cout << "[Tu-154] время, с: " << po_toplivu.vremya_itog() << endl;
	cout << "[Tu-154] топливо, кг: " << po_toplivu.toplivo_itog() << endl;
	cout << "[Tu-154] дальность, м: " << po_toplivu.dalnost_itog() << endl;
	cout << "[Tu-154] годных участков: " << sk_fuel << endl;
	cout << endl;

	cout << "[Tu-154] минимум времени" << endl;
	po_vremeni.pechat();
	cout << "[Tu-154] время, с: " << po_vremeni.vremya_itog() << endl;
	cout << "[Tu-154] топливо, кг: " << po_vremeni.toplivo_itog() << endl;
	cout << "[Tu-154] дальность, м: " << po_vremeni.dalnost_itog() << endl;
	cout << "[Tu-154] годных участков: " << sk_time << endl;

	if (!po_toplivu.zapis_csv("variant6_min_fuel.csv")) {
		cout << "[Tu-154] не открыт variant6_min_fuel.csv" << endl;
		return 1;
	}
	if (!po_vremeni.zapis_csv("variant6_min_time.csv")) {
		cout << "[Tu-154] не открыт variant6_min_time.csv" << endl;
		return 1;
	}
	if (!vyzov_grafikov()) {
		cout << "[Tu-154] графики не построены" << endl;
		return 1;
	}
	return 0;
}

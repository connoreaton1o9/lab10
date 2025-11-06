#include <bits/stdc++.h>
using namespace std;

// Check whether s is a valid "double" per lab rules:
// optional leading '+' or '-'
// digits sequence, optional decimal point but if '.' appears there must be at least one digit on BOTH sides
bool isValidDouble(const string &s_raw) {
    if (s_raw.empty()) return false;
    string s = s_raw;
    size_t i = 0;
    if (s[0] == '+' || s[0] == '-') {
        if (s.size() == 1) return false;
        i = 1;
    }
    // find decimal point (at most one)
    int dotCount = 0;
    for (size_t j = i; j < s.size(); ++j) {
        char c = s[j];
        if (c == '.') dotCount++;
        else if (!isdigit((unsigned char)c)) return false;
        if (dotCount > 1) return false;
    }
    if (dotCount == 0) {
        // must have at least one digit after sign
        return (s.size() - i) >= 1;
    } else {
        // ensure at least one digit before and after dot
        auto pos = s.find('.');
        if (pos == string::npos) return false; // should not happen
        // at least one digit on left of dot (after sign)
        if (pos <= (int)i) return false;
        // at least one digit on right of dot
        if (pos + 1 >= (int)s.size()) return false;
        // ensure digits on both sides are present (we already checked characters)
        return true;
    }
}

// remove leading zeros from integer part, keep a single '0' if empty
string stripLeadingZeros(const string &intpart) {
    size_t pos = 0;
    while (pos < intpart.size() && intpart[pos] == '0') pos++;
    if (pos == intpart.size()) return "0";
    return intpart.substr(pos);
}

// remove trailing zeros from fractional part
string stripTrailingZerosFrac(const string &frac) {
    if (frac.empty()) return "";
    int j = (int)frac.size() - 1;
    while (j >= 0 && frac[j] == '0') j--;
    if (j < 0) return "";
    return frac.substr(0, j+1);
}

// Normalize token: extract sign, integer part, fractional part (no sign in parts)
struct NumParts {
    int sign; // +1 or -1
    string intp; // integer part (no leading zeros unless "0")
    string frac; // fractional part (no trailing zeros ideally; we keep raw for computation)
};
NumParts parseAndNormalize(const string &tok) {
    string s = tok;
    NumParts np;
    np.sign = 1;
    size_t idx = 0;
    if (s[0] == '+' || s[0] == '-') {
        if (s[0] == '-') np.sign = -1;
        idx = 1;
    }
    string rest = s.substr(idx);
    size_t dot = rest.find('.');
    string ip, fp;
    if (dot == string::npos) {
        ip = rest;
        fp = "";
    } else {
        ip = rest.substr(0, dot);
        fp = rest.substr(dot+1);
    }
    // remove leading zeros from integer part but keep at least "0"
    ip = stripLeadingZeros(ip);
    // fractional part: keep as-is for now (trailing zeros matter for precision alignment); later we'll strip when producing final output
    np.intp = ip;
    np.frac = fp;
    return np;
}

// compare absolute magnitudes of two numbers (given normalized NumParts)
// return 1 if a > b, 0 if equal, -1 if a < b
int compareAbs(const NumParts &a, const NumParts &b) {
    // compare integer lengths
    if (a.intp.size() != b.intp.size()) return (a.intp.size() > b.intp.size()) ? 1 : -1;
    if (a.intp != b.intp) return (a.intp > b.intp) ? 1 : -1;
    // integer parts equal; compare fractional parts lexicographically by padding shorter with zeros
    size_t maxf = max(a.frac.size(), b.frac.size());
    for (size_t i = 0; i < maxf; ++i) {
        char ca = (i < a.frac.size()) ? a.frac[i] : '0';
        char cb = (i < b.frac.size()) ? b.frac[i] : '0';
        if (ca != cb) return (ca > cb) ? 1 : -1;
    }
    return 0;
}

// add absolute values of a and b (both NumParts). returns NumParts with sign = +1 and intp/frac as result
NumParts addAbs(const NumParts &A, const NumParts &B) {
    // align fractional lengths by padding right with zeros
    size_t fa = A.frac.size(), fb = B.frac.size();
    size_t fmax = max(fa, fb);
    string fa_p = A.frac + string(fmax - fa, '0');
    string fb_p = B.frac + string(fmax - fb, '0');
    // add fractional from right to left
    string frac_res(fmax, '0');
    int carry = 0;
    for (int i = (int)fmax - 1; i >= 0; --i) {
        int s = (fa_p[i]-'0') + (fb_p[i]-'0') + carry;
        frac_res[i] = char('0' + (s % 10));
        carry = s / 10;
    }
    // add integer parts from right to left
    string ia = A.intp;
    string ib = B.intp;
    // reverse for easier addition
    string ra = string(ia.rbegin(), ia.rend());
    string rb = string(ib.rbegin(), ib.rend());
    size_t imax = max(ra.size(), rb.size());
    string int_res;
    for (size_t i = 0; i < imax; ++i) {
        int da = (i < ra.size()) ? ra[i]-'0' : 0;
        int db = (i < rb.size()) ? rb[i]-'0' : 0;
        int s = da + db + carry;
        int_res.push_back(char('0' + (s % 10)));
        carry = s / 10;
    }
    if (carry) int_res.push_back(char('0' + carry));
    // reverse back
    reverse(int_res.begin(), int_res.end());
    // strip leading zeros on integer (but keep single '0')
    int_res = stripLeadingZeros(int_res);
    // strip trailing zeros on fractional (we'll keep empty if all zeros)
    string frac_final = stripTrailingZerosFrac(frac_res);
    NumParts out;
    out.sign = 1;
    out.intp = int_res;
    out.frac = frac_final;
    return out;
}

// subtract absolute values: compute |A| - |B|, assuming |A| >= |B|. result sign positive
NumParts subAbs(const NumParts &A, const NumParts &B) {
    // |A| >= |B| by caller
    size_t fa = A.frac.size(), fb = B.frac.size();
    size_t fmax = max(fa, fb);
    string fa_p = A.frac + string(fmax - fa, '0');
    string fb_p = B.frac + string(fmax - fb, '0');
    // subtract fractional (A - B), right to left, with borrow
    string frac_res(fmax, '0');
    int borrow = 0;
    for (int i = (int)fmax - 1; i >= 0; --i) {
        int va = (fa_p[i]-'0') - borrow;
        int vb = (fb_p[i]-'0');
        if (va < vb) {
            va += 10;
            borrow = 1;
        } else {
            borrow = 0;
        }
        frac_res[i] = char('0' + (va - vb));
    }
    // subtract integer parts
    string ra = string(A.intp.rbegin(), A.intp.rend());
    string rb = string(B.intp.rbegin(), B.intp.rend());
    size_t imax = max(ra.size(), rb.size());
    string int_res;
    for (size_t i = 0; i < imax; ++i) {
        int da = (i < ra.size()) ? ra[i]-'0' : 0;
        int db = (i < rb.size()) ? rb[i]-'0' : 0;
        int v = da - db - borrow;
        if (v < 0) {
            v += 10;
            borrow = 1;
        } else borrow = 0;
        int_res.push_back(char('0' + v));
    }
    // remove leading zeros after reversing
    while (int_res.size() > 1 && int_res.back() == '0') int_res.pop_back();
    reverse(int_res.begin(), int_res.end());
    int_res = stripLeadingZeros(int_res);
    string frac_final = stripTrailingZerosFrac(frac_res);
    NumParts out;
    out.sign = 1;
    out.intp = int_res;
    out.frac = frac_final;
    return out;
}

// Add two tokens (strings representing validated numbers) and return result string
string addStrings(const string &a_tok, const string &b_tok) {
    NumParts A = parseAndNormalize(a_tok);
    NumParts B = parseAndNormalize(b_tok);
    // handle signs
    if (A.sign == B.sign) {
        NumParts res = addAbs(A, B);
        res.sign = A.sign;
        // format
        string out;
        if (res.sign < 0 && !(res.intp == "0" && res.frac.empty())) out.push_back('-');
        out += res.intp;
        if (!res.frac.empty()) {
            out.push_back('.');
            out += res.frac;
        }
        return out;
    } else {
        // subtract smaller magnitude from larger, sign of larger
        int cmp = compareAbs(A, B);
        if (cmp == 0) return "0"; // cancels out
        if (cmp > 0) {
            // |A| > |B| -> result sign A.sign
            NumParts res = subAbs(A, B);
            res.sign = A.sign;
            string out;
            if (res.sign < 0 && !(res.intp == "0" && res.frac.empty())) out.push_back('-');
            out += res.intp;
            if (!res.frac.empty()) {
                out.push_back('.');
                out += res.frac;
            }
            return out;
        } else {
            NumParts res = subAbs(B, A);
            res.sign = B.sign;
            string out;
            if (res.sign < 0 && !(res.intp == "0" && res.frac.empty())) out.push_back('-');
            out += res.intp;
            if (!res.frac.empty()) {
                out.push_back('.');
                out += res.frac;
            }
            return out;
        }
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " inputfile\n";
        return 1;
    }
    ifstream fin(argv[1]);
    if (!fin) {
        cerr << "Cannot open file: " << argv[1] << "\n";
        return 1;
    }
    string line;
    int lineno = 0;
    while (getline(fin, line)) {
        lineno++;
        // trim line and split into tokens
        stringstream ss(line);
        string s1, s2;
        if (!(ss >> s1)) {
            cout << "Line " << lineno << ": missing first number\n";
            continue;
        }
        if (!(ss >> s2)) {
            cout << "Line " << lineno << ": missing second number\n";
            continue;
        }
        bool v1 = isValidDouble(s1);
        bool v2 = isValidDouble(s2);
        if (!v1 || !v2) {
            if (!v1 && !v2)
                cout << "Line " << lineno << ": both numbers invalid (" << s1 << ", " << s2 << ")\n";
            else if (!v1)
                cout << "Line " << lineno << ": first number invalid (" << s1 << ")\n";
            else
                cout << "Line " << lineno << ": second number invalid (" << s2 << ")\n";
            continue;
        }
        string sum = addStrings(s1, s2);
        cout << sum << "\n";
    }
    return 0;
}


// Easter egg of game 1: Zombie Girl and Zombie Boy of SMT if... in the uniforms of Shujin Academy and St. Hermelin High School.
// The pictures are the owner's own, redressed row by row; a letter is a colour. pack.cs puts them behind the other demons.
using System; using System.Collections.Generic; using System.Text; using System.Text.RegularExpressions;
class School {
 public static string[] Name = { "Shujin Zombie Girl", "Shujin Zombie Boy", "St. H Zombie Girl", "St. H Zombie Boy" }; public static List<byte[]> Pic = new List<byte[]>(), Pal = new List<byte[]>();
 static IfRom g; static Dictionary<char,int> Skin() { return new Dictionary<char,int>{ {'1',0x101010},{'3',0x381838},{'4',0x583838},{'5',0x785858},{'6',0x987858},{'B',0x381818},{'C',0x581818} }; }
 static string[] Base(int id, int x0, int w) { var f = g.Field(id); var s = new string[112]; for (int y = 0; y < 112; y++) { var b = new StringBuilder(); for (int x = x0; x < x0 + w; x++) { int c = f[y * 128 + x]; b.Append(c == 0 ? '.' : "0123456789ABCDEF"[c]); } s[y] = b.ToString(); } return s; }
 static void Put(string[] s, int y, string t) { int w = s[y].Length; if (t.Length != w) throw new Exception("row " + y); s[y] = t.PadRight(w, '.').Substring(0, w); }
 static void Seg(string[] s, int y, int x, string t) { s[y] = s[y].Substring(0, x) + t + s[y].Substring(x + t.Length); }
 static string Map(string s, string a, string b) { var o = new StringBuilder(); foreach (char c in s) { int k = a.IndexOf(c); o.Append(k < 0 ? c : b[k]); } return o.ToString(); }
 static void Fill(string[] s, char what, Func<int,int,int,int,char> f) { for (int y = 0; y < 112; y++) { var c = s[y].ToCharArray(); for (int x = 0; x < c.Length; ) { if (c[x] != what) { x++; continue; } int e = x; while (e < c.Length && c[e] == what) e++; for (int i = x; i < e; i++) c[i] = f(i, y, x, e); x = e; } s[y] = new string(c); } }
 static void Keep(string[] s, Dictionary<char,int> p, int x0) {
  var f = new byte[128 * 128]; var pal = new byte[32]; var used = new List<char>();
  for (int y = 0; y < 112; y++) for (int x = 0; x < s[y].Length; x++) { char c = s[y][x]; if (c == '.') continue; int k = used.IndexOf(c); if (k < 0) { k = used.Count; used.Add(c); if (k > 14) throw new Exception("too many colours"); int v = p[c], e = (v >> 19 & 31) | (v >> 11 & 31) << 5 | (v >> 3 & 31) << 10; pal[k * 2 + 2] = (byte)e; pal[k * 2 + 3] = (byte)(e >> 8); } f[y * 128 + x0 + x] = (byte)(k + 1); }
  Pic.Add(f); Pal.Add(pal);
 }
 public static void Make(IfRom rom) {
  g = rom; string[] s;
  var sh = Skin(); sh['7'] = 0x181820; sh['8'] = 0x282830; sh['9'] = 0x404048; sh['E'] = 0xE0E0E0; sh['D'] = 0x9898A0; sh['R'] = 0xD02030; sh['r'] = 0x801828; sh['G'] = 0x888078;
  var he = Skin(); he['7'] = 0x384038; he['8'] = 0x586858; he['9'] = 0x809080; he['A'] = 0xA0B098; he['N'] = 0x202860; he['E'] = 0xE8E8E0; he['D'] = 0xA0A8A0; he['K'] = 0x3870C0;
  // --- Shujin, girl
  s = Base(0xDC, 50, 26);
  Put(s,56,".43319....DEED1..........."); Put(s,57,".5334599998EEEED9........."); Put(s,58,"4511D88989DEED8999........"); Put(s,59,"4..ED888198EED7799899....."); Put(s,60,"...1188818998E78989999....");
  Put(s,61,"....188118998R87799899...."); Put(s,62,".......118998887799898...."); Put(s,63,".......1889988877EDE78...."); Put(s,64,".......1999988877E1E78...."); Put(s,65,".......89998R87798E978....");
  Put(s,66,".......999988877989988...."); Put(s,67,".......999988887799888...."); Put(s,68,".......9998R88871999888..."); Put(s,69,".......9999888871999888..."); Put(s,70,"......99998888871999888..."); Put(s,71,"......99999R88871999988...");
  Put(s,72,"......99999888871998988..."); Put(s,73,".....9999988888871997888.."); Put(s,74,".....999999R888871999788.."); Put(s,75,".....9999998888871999988.."); Put(s,76,".....7777777777771999988.."); Put(s,77,"....SSSSSSSSSSSSSS1999888.");
  Put(s,78,"....SSSSSSSSSSSSSSS999888."); Put(s,79,"....SSSSSSSSSSSSSSSS89888."); Put(s,80,"....SSSSSSSSSSSSSSSSS1DDD."); Put(s,81,"....SSSSSSSSSSSSSSSSS.DD3."); Put(s,82,"....SSS778SSSSSSSSSSS..33."); Put(s,83,"....SS17888SSSSSSSSSS..433");
  Put(s,84,"....1118888871SSSSSSS..43."); Put(s,85,"....1118998871777SSSS...4."); Put(s,86,"....1119999811177771S.....");
  for (int y = 87; y < 106; y++) s[y] = Map(s[y], "345ED", "78987"); for (int y = 106; y < 111; y++) s[y] = Map(s[y], "ED", "Rr"); Seg(s,109,5,"rRr"); Seg(s,108,19,"r"); Seg(s,109,18,"rr");
  Fill(s, 'S', (x, y, a, e) => { int v = (x + (y - 75) / 5) % 5, h = (y - 74 + (x < 10 ? 1 : 0)) % 6; return v == 1 && h == 2 ? 'R' : v == 1 || h == 2 ? 'r' : h == 5 && x % 2 == 0 ? 'G' : v == 0 ? '7' : '8'; });
  Keep(s, sh, 50);
  // --- Shujin, boy
  s = Base(0xDD, 46, 34);
  Put(s,54,"................EEEED............."); Put(s,55,"...............9EEEED9............"); Put(s,56,"...............99EEEEDD988........"); Put(s,57,"...............99EEEED9988........"); Put(s,58,"..............9999EEEED9888.......");
  Seg(s,59,12,"9998999EEE98888"); Seg(s,60,11,"9999988999EE9888"); Seg(s,61,11,"9999989999E99888"); Seg(s,62,11,"99989989991997E88"); Seg(s,63,11,"8999898999919E1E8"); Seg(s,64,11,"88998998999199EE88"); Seg(s,65,11,"998989998991998788"); Seg(s,66,11,"999989998999198788"); Seg(s,67,11,"9999899998991887888"); Seg(s,68,11,"9999899998991887888"); Seg(s,69,11,"99988999998918887888"); Seg(s,70,11,"99988999998991887888");
  Seg(s,75,20,"9"); Seg(s,80,20,"9"); for (int y = 71; y < 82; y++) s[y] = s[y].Substring(0, 20) + Regex.Replace(s[y].Substring(20, 8), "1+[DE]+", m => new string('9', m.Length - 2) + "81") + s[y].Substring(28);
  Seg(s,82,12,"88999999888871"); Seg(s,83,12,"88999999888871");
  for (int y = 62; y < 84; y++) { var c = s[y].ToCharArray(); for (int x = 20; x < 27; x++) if (c[x] == '1') { c[x] = y == 63 || y == 69 || y == 75 || y == 81 ? 'R' : '7'; break; } s[y] = new string(c); }
  Legs(s); Fill(s, 'S', (x, y, a, e) => { int o = x - a, h = (y + o / 2) % 7; return o == 2 && h == 0 ? 'R' : o == 2 || h == 0 ? 'r' : h == 3 && o != 0 ? 'G' : o == 0 ? '7' : '8'; }); Fill(s, 'T', (x, y, a, e) => { int h = y % 7; return h == 0 || x - a == 2 && y < 104 ? 'r' : h == 3 && x % 2 == 0 ? 'G' : '7'; });
  Keep(s, sh, 46);
  // --- St. Hermelin, girl
  s = Base(0xDC, 50, 26);
  Put(s,56,".43319.....441............"); Put(s,57,".5334599999ENNEE9........."); Put(s,58,"4511D88989ENNE9899........"); Put(s,59,"4..ED888198NN99889899....."); Put(s,60,"...118881899NN88989999....");
  Put(s,61,"....18811899NNN8799899...."); Put(s,62,".......11899NNN8799898...."); Put(s,63,".......18899NNN87K9978...."); Put(s,64,".......1999NNNN8799978...."); Put(s,65,".......8999ENNE8899978....");
  Put(s,66,".......99998EE88799988...."); Put(s,67,".......99918N887799888...."); Put(s,68,".......9988888871999888..."); Put(s,69,"........777EE7771999888..."); Put(s,70,".......7888888871999888..."); Put(s,71,".......PPPPPPPPP1999988...");
  Put(s,72,"......PPPPPPPPPPP998988..."); Put(s,73,"......PPPPPPPPPPP1997888.."); Put(s,74,".....PPPPPPPPPPPP1999788.."); Put(s,75,".....PPPPPPPPPPPPP999988.."); Put(s,76,"....PPPPPPPPPPPPPP999988.."); Put(s,77,"....PPPPPPPPPPPPPP1999888.");
  Put(s,78,"....PPPPPPPPPPPPPPP999888."); Put(s,79,"....PPPPPPPPPPPPPPPP89888."); Put(s,80,"....PPPPPPPPPPPPPPPPPEEED."); Put(s,81,"....PPPPPPPPPPPPPPPPP.DE3."); Put(s,82,"....PPP334PPPPPPPPPPP..33."); Put(s,83,"....PP13444PPPPPPPPPP..433");
  Put(s,84,"....1114444431PPPPPPP..43."); Put(s,85,"....1114554431333PPPP...4."); Put(s,86,"....1115555411133331P.....");
  for (int y = 107; y < 111; y++) s[y] = Map(s[y], "ED", "11");
  Fill(s, 'P', (x, y, a, e) => { double t = (x - 12.0) / (6 + (y - 70) * .22); int k = (int)Math.Floor((t + 2) * 3.2 * 2); return y >= 82 && x < 7 ? '8' : k % 4 == 0 ? '7' : k % 4 == 1 ? '8' : k % 4 == 2 && x < 13 ? 'A' : '9'; });
  Keep(s, he, 50);
  // --- St. Hermelin, boy
  s = Base(0xDD, 46, 34);
  Put(s,53,"...............111111............."); Put(s,54,"...............1111E1............."); Put(s,55,"...............9111119............"); Seg(s,56,15,"99991998988"); Seg(s,57,15,"99999199988"); Seg(s,58,14,"9999991999888"); Seg(s,59,12,"999899991999888"); Seg(s,60,11,"9999988991999888"); Seg(s,61,11,"9999989999199888");
  Seg(s,62,11,"9998998999199KK88"); Seg(s,63,11,"8999898999919KE88"); Seg(s,64,11,"8899899899919KE788"); Seg(s,65,11,"998989998991998788"); Seg(s,66,11,"999989998999198788"); Seg(s,67,11,"9999899998991887888"); Seg(s,68,11,"9999899998991887888"); Seg(s,69,11,"99988999998918887888"); Seg(s,70,11,"99988999998991887888");
  Seg(s,75,20,"9"); Seg(s,80,20,"9"); for (int y = 71; y < 82; y++) s[y] = s[y].Substring(0, 20) + Regex.Replace(s[y].Substring(20, 8), "1+[DE]+", m => new string('9', m.Length - 2) + "81") + s[y].Substring(28);
  Seg(s,82,12,"88999999888871"); Seg(s,83,12,"88999999888871");
  Legs(s); Fill(s, 'S', (x, y, a, e) => x == a || x == e - 1 ? '8' : x - a == 2 ? 'A' : '9'); Fill(s, 'T', (x, y, a, e) => x == e - 1 || x == a ? '7' : '8');
  Keep(s, he, 46);
 }
 static void Legs(string[] s) {   // S the front leg, T the far one
  for (int y = 98; y < 106; y++) { var c = s[y].ToCharArray(); int n = 0; for (int x = 33; x >= 13; x--) if (c[x] == '1') { n++; c[x] = 'T'; } s[y] = new string(c); }
  Seg(s, 84, 13, "SS99999888"); for (int y = 85; y < 107; y++) { var c = s[y].ToCharArray(); bool far = false, seen = false; for (int x = 5; x < 26; x++) { if ("789ADET".IndexOf(c[x]) >= 0 && !(y < 88 && x < 11)) { seen = true; c[x] = far ? 'T' : 'S'; } else if (seen) far = true; } s[y] = new string(c); }
 }
}

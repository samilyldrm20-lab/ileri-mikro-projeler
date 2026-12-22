using System;
using System.Drawing;
using System.IO.Ports;
using System.Windows.Forms;

namespace SaatLCD
{
	public partial class MainForm : Form
	{
		// ================== PENCEREDEKI ELEMANLAR ==================
		SerialPort serialPort1 = new SerialPort();
		ComboBox comboPort   = new ComboBox();
		TextBox  textBaud    = new TextBox();
		TextBox  textMetin   = new TextBox();
		Label    lblDurum    = new Label();
		Button   btnYenile, btnPortAc, btnPortKapat, btnVeriGonder, btnSaatGonder;

		public MainForm()
		{
			InitializeComponent();
			Ekrani_Olustur();
		}

		// ================== PENCEREYI KODLA OLUSTUR ==================
		void Ekrani_Olustur()
		{
			this.Text = "Tiva Saat ve Metin";
			this.ClientSize = new Size(360, 210);
			this.FormBorderStyle = FormBorderStyle.FixedSingle;
			this.MaximizeBox = false;

			// 1. satir: Port secimi
			Label_Ekle("Port:", 15, 18);
			comboPort.Location = new Point(70, 15);
			comboPort.Width = 90;
			comboPort.DropDownStyle = ComboBoxStyle.DropDownList;
			this.Controls.Add(comboPort);
			btnYenile = Buton_Ekle("Yenile", 170, 13, 80);
			btnYenile.Click += BtnYenileClick;

			// 2. satir: Baud + Port ac/kapat
			Label_Ekle("Baud:", 15, 50);
			textBaud.Location = new Point(70, 47);
			textBaud.Width = 90;
			textBaud.Text = "9600";
			this.Controls.Add(textBaud);
			btnPortAc = Buton_Ekle("Port Ac", 170, 45, 80);
			btnPortAc.Click += BtnPortAcClick;
			btnPortKapat = Buton_Ekle("Port Kapat", 260, 45, 85);
			btnPortKapat.Click += BtnPortKapatClick;

			// 3. satir: Metin kutusu (LCD satiri 16 karakter)
			Label_Ekle("Metin:", 15, 95);
			textMetin.Location = new Point(70, 92);
			textMetin.Width = 275;
			textMetin.MaxLength = 16;
			this.Controls.Add(textMetin);

			// 4. satir: Gonder butonlari
			btnVeriGonder = Buton_Ekle("Veri Gonder", 70, 125, 130);
			btnVeriGonder.Click += BtnVeriGonderClick;
			btnSaatGonder = Buton_Ekle("Saat Gonder", 215, 125, 130);
			btnSaatGonder.Click += BtnSaatGonderClick;

			// En alt: Durum yazisi
			lblDurum.Location = new Point(15, 175);
			lblDurum.Width = 330;
			this.Controls.Add(lblDurum);

			this.FormClosing += MainFormFormClosing;

			PortlariListele();
			PortDurumu(false);
			Durum("Port kapali. Portu sec ve 'Port Ac'a bas.");
		}

		Button Buton_Ekle(string yazi, int x, int y, int genislik)
		{
			Button b = new Button();
			b.Text = yazi;
			b.Location = new Point(x, y);
			b.Width = genislik;
			this.Controls.Add(b);
			return b;
		}

		void Label_Ekle(string yazi, int x, int y)
		{
			Label l = new Label();
			l.Text = yazi;
			l.Location = new Point(x, y);
			l.Width = 50;
			this.Controls.Add(l);
		}

		// ================== YARDIMCI FONKSIYONLAR ==================
		void PortlariListele()
		{
			comboPort.Items.Clear();
			comboPort.Items.AddRange(SerialPort.GetPortNames());
			if (comboPort.Items.Count > 0)
			{
				comboPort.SelectedIndex = 0;
			}
		}

		void PortDurumu(bool acik)
		{
			btnPortAc.Enabled     = !acik;
			btnPortKapat.Enabled  = acik;
			btnVeriGonder.Enabled = acik;
			btnSaatGonder.Enabled = acik;
			comboPort.Enabled     = !acik;
			btnYenile.Enabled     = !acik;
		}

		void Durum(string yazi)
		{
			lblDurum.Text = yazi;
		}

		// LCD'de Turkce harf yok -> en yakin harfe cevir.
		// '$' bitis isareti oldugu icin metnin icinden silinir.
		string MetniDuzelt(string s)
		{
			string tr = "çÇğĞıİöÖşŞüÜ"; // çÇğĞıİöÖşŞüÜ
			string en = "cCgGiIoOsSuU";
			for (int i = 0; i < tr.Length; i++)
			{
				s = s.Replace(tr[i], en[i]);
			}
			s = s.Replace("$", "");
			return s;
		}

		// ================== BUTONLAR ==================
		void BtnYenileClick(object sender, EventArgs e)
		{
			PortlariListele();
		}

		void BtnPortAcClick(object sender, EventArgs e)
		{
			if (comboPort.Text == "")
			{
				MessageBox.Show("Port bulunamadi. Tiva takili mi? 'Yenile'ye bas.");
				return;
			}

			try
			{
				serialPort1.PortName = comboPort.Text;
				serialPort1.BaudRate = Convert.ToInt32(textBaud.Text);
				serialPort1.Open();
				PortDurumu(true);
				Durum(comboPort.Text + " acik.");
			}
			catch (Exception ex)
			{
				MessageBox.Show("Port acilamadi:\n" + ex.Message);
			}
		}

		void BtnPortKapatClick(object sender, EventArgs e)
		{
			if (serialPort1.IsOpen)
			{
				serialPort1.Close();
			}
			PortDurumu(false);
			Durum("Port kapali.");
		}

		// Metin: *metin$
		void BtnVeriGonderClick(object sender, EventArgs e)
		{
			if (!serialPort1.IsOpen) return;

			string metin = MetniDuzelt(textMetin.Text);
			serialPort1.Write("*" + metin + "$");
			Durum("Metin gonderildi: " + metin);
		}

		// Saat: #SSDDss  (ornek: #143005)
		void BtnSaatGonderClick(object sender, EventArgs e)
		{
			if (!serialPort1.IsOpen) return;

			DateTime simdi = DateTime.Now;
			serialPort1.Write("#" + simdi.ToString("HHmmss"));
			Durum("Saat gonderildi: " + simdi.ToString("HH.mm.ss"));
		}

		// Pencere kapanirken portu birak
		void MainFormFormClosing(object sender, FormClosingEventArgs e)
		{
			if (serialPort1.IsOpen)
			{
				serialPort1.Close();
			}
		}
	}
}
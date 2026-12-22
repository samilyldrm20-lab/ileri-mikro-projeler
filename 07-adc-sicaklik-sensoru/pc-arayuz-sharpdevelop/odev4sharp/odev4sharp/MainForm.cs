// ==============================================================
// ODEV 4 - SHARPDEVELOP TARAFI
//
// DIKKAT: SharpDevelop'ta projenin adi aynen   odev4sharp   olmali.
//         Asagidaki "namespace odev4sharp" ile ayni olmazsa derlenmez.
//
// Tiva'dan saniyede bir gelen ADC degeri pencerenin sag altinda gorunur.
// Onceki odeve gore degisen yerler [YENI] ile isaretli.
// ==============================================================
using System;
using System.Drawing;
using System.IO.Ports;
using System.Windows.Forms;

namespace odev4sharp
{
	public partial class MainForm : Form
	{
		// ================== PENCEREDEKI ELEMANLAR ==================
		SerialPort serialPort1 = new SerialPort();
		ComboBox comboPort   = new ComboBox();
		TextBox  textBaud    = new TextBox();
		TextBox  textMetin   = new TextBox();
		Label    lblDurum    = new Label();
		Label    lblAdc      = new Label();		// [YENI] ADC degeri
		Button   btnYenile, btnPortAc, btnPortKapat, btnVeriGonder, btnSaatGonder;

		public MainForm()
		{
			InitializeComponent();
			Ekrani_Olustur();
		}

		// ================== PENCEREYI KODLA OLUSTUR ==================
		void Ekrani_Olustur()
		{
			this.Text = "Odev 4 - ADC";
			this.ClientSize = new Size(360, 260);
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

			// 3. satir: Metin kutusu (16 harf yazilir, Tiva ilk 11'ini gosterir)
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

			// 5. satir: Durum yazisi
			lblDurum.Location = new Point(15, 170);
			lblDurum.Width = 330;
			this.Controls.Add(lblDurum);

			// Sag alt kose: Tiva'dan gelen ADC degeri [YENI]
			Label_Ekle("ADC:", 165, 220);
			lblAdc.Location = new Point(215, 203);
			lblAdc.Size = new Size(130, 48);
			lblAdc.Font = new Font("Consolas", 28, FontStyle.Bold);
			lblAdc.TextAlign = ContentAlignment.MiddleRight;
			lblAdc.Text = "----";
			this.Controls.Add(lblAdc);

			// Tiva'dan veri gelince bu fonksiyon calissin [YENI]
			serialPort1.ReadTimeout = 500;		// satir yarim kalirsa en fazla yarim saniye bekle
			serialPort1.DataReceived += SerialPort1DataReceived;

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
			// Sirasiyla: c C g G i I o O s S u U harflerinin Turkce halleri
			string tr = "\u00E7\u00C7\u011F\u011E\u0131\u0130\u00F6\u00D6\u015F\u015E\u00FC\u00DC";
			string en = "cCgGiIoOsSuU";
			for (int i = 0; i < tr.Length; i++)
			{
				s = s.Replace(tr[i], en[i]);
			}
			s = s.Replace("$", "");
			return s;
		}

		// ================== TIVA'DAN GELEN ADC DEGERI ================== [YENI]
		// Veri gelince kendiliginden calisir (Tiva'daki UART kesmesinin bilgisayardaki hali)
		void SerialPort1DataReceived(object sender, SerialDataReceivedEventArgs e)
		{
			try
			{
				string satir = serialPort1.ReadLine();					// satir sonuna kadar oku
				this.BeginInvoke(new Action<string>(AdcGoster), satir);	// pencereye "bunu yaz" de
			}
			catch (Exception)
			{
				// Port kapandi ya da satir yarim kaldi: bu veriyi atla
			}
		}

		void AdcGoster(string satir)
		{
			if (satir.Length == 4)		// 4 rakam tam geldiyse goster
			{
				lblAdc.Text = satir;
			}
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
			lblAdc.Text = "----";		// [YENI] port kapaliyken eski sayi kalmasin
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
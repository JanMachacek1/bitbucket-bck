import smtplib
import os
from os.path import basename
from email.mime.application import MIMEApplication
from email.mime.multipart import MIMEMultipart
from email.mime.text import MIMEText
from email import encoders

class Sender:

    def __init__(self, config):
        self.config = config

    def sendmail(self, subject, body, fname):
        try:
            msg = MIMEMultipart('alternative')
            msg['Subject'] = subject
            msg['From'] = self.config['FromAddress']
            msg['To'] = self.config['ToAddress']
            plain = body
            plain = plain.rstrip('\r')
            eol = "<br />".join(plain.split('\n'))
            html = f"<html><head></head><body><pre>{eol}</pre></body></html>"

            if fname:
                with open(fname, 'r') as fo:
                    content = fo.read()
                    onlyfile, extension = os.path.splitext(fname)

                    if extension[:4] == '.htm':
                        html = f"<html><head></head><body><pre>{eol}</pre><h2>{onlyfile}:</h2><p>{content}</p></body></html>"
                    else:
                        attach = MIMEApplication(content,_subtype=extension)
                        attach.add_header('Content-Disposition','attachment',filename=fname)
                        msg.attach(attach)

            msg.attach(MIMEText(plain, 'plain'))
            msg.attach(MIMEText(html, 'html'))

            server = smtplib.SMTP(self.config['SmtpServer'], 587)
            server.starttls()
            server.login(self.config['FromAddress'], self.config['Password'])
            server.sendmail(self.config['FromAddress'], self.config['ToAddress'], msg.as_string())
            server.quit()
            print("Email uspesne odeslan")

        except Exception as e:
            print("Behem odeslani emailu nastala chyba - " + str(e))



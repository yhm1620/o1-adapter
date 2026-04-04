# SPDX-License-Identifier: LicenseRef-CSSL-1.0
# Copyright: Fraunhofer Heinrich Hertz Institute

FROM python:3.11-slim-bullseye

COPY requirements.txt .
RUN pip install -r requirements.txt
#COPY servertest.py .
COPY cu_servertest.py servertest.py

CMD ["python3", "servertest.py"]

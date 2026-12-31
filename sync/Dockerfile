FROM python:3.12-slim
WORKDIR /app
COPY server.py /app/server.py
ENV YUUKII_SYNC_PORT=8787
ENV YUUKII_SYNC_DIR=/data
VOLUME /data
EXPOSE 8787
CMD ["python", "/app/server.py"]

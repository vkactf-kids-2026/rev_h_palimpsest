# Build context: the task root, NOT deploy/.
# This optional image serves exactly the public handout; it is not a checker.
FROM python:3.12-alpine
WORKDIR /public
COPY give/ /public/
USER 65534:65534
EXPOSE 8000
CMD ["python", "-B", "-m", "http.server", "8000", "--bind", "0.0.0.0", "--directory", "/public"]

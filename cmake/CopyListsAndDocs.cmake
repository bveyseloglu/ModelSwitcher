# Copies the model lists, the README and the documentation from FROM to TO, the folder of the program.
file(GLOB lists "${FROM}/models*.json")
file(COPY ${lists} "${FROM}/README.md" "${FROM}/docs" DESTINATION "${TO}")
